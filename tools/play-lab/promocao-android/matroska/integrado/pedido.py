"""Aplica o pedido 1.8.0 aos adaptadores descartáveis. Nenhum leitor é editado."""
from pathlib import Path


def adaptar(nome, *substituicoes):
    destino = Path(nome)
    fonte = destino.read_text()
    for antigo, novo in substituicoes:
        if fonte.count(antigo) != 1:
            raise ValueError(f"Trecho do adaptador mudou em {nome}")
        fonte = fonte.replace(antigo, novo)
    destino.write_text(fonte)


# Mesmas operações de ProgressiveMediaPeriod.ExtractingLoadable.buildDataSpec
# e createIcyMetadataHeaders na etiqueta 1.8.0. Esta ficha não usa cacheKey.
adaptar("Extracao.java",
        ("import androidx.media3.extractor.*;", """import androidx.media3.extractor.*;
import androidx.media3.extractor.metadata.icy.IcyHeaders;"""),
        ("    public void ler(DataSource fonte,", """    public static DataSpec progressivo(Uri uri, long pos) {
        return new DataSpec.Builder().setUri(uri).setPosition(pos).setKey(null)
            .setFlags(DataSpec.FLAG_DONT_CACHE_IF_LENGTH_UNKNOWN | DataSpec.FLAG_ALLOW_CACHE_FRAGMENTATION)
            .setHttpRequestHeaders(Collections.singletonMap(
                IcyHeaders.REQUEST_HEADER_ENABLE_METADATA_NAME, IcyHeaders.REQUEST_HEADER_ENABLE_METADATA_VALUE))
            .build();
    }

    public void ler(DataSource fonte,"""),
        ("new DataSpec.Builder().setUri(uri).setPosition(pos).build()", "progressivo(uri, pos)"))

# Verifique no socket que a abertura serial obteve o cabeçalho esperado.
adaptar("Medir.kt",
        ('check(cab.first().startsWith("GET /video.mkv "))',
         'check(cab.first().startsWith("GET /video.mkv ") || cab.first().startsWith("GET /video.mkv?outra "))'),
        ("val t = System.nanoTime()", """if (perfil == "semCorpoInicial" && faixa == null) {
                saida.flush()
                aguardar(System.nanoTime() + 700_000_000L)
            }
            val t = System.nanoTime()"""),
        ("val solicitado: Long, val instante: Long)", "val solicitado: Long, val instante: Long, val icy: Boolean)"),
        ("val pedido = Pedido(inicio, solicitado, System.nanoTime())",
         """val icy = cab.count { it.trim().equals("Icy-MetaData: 1", true) } == 1
        val pedido = Pedido(inicio, solicitado, System.nanoTime(), icy)"""))
adaptar("MedirMkv.kt",
        ("val campos = mutableListOf<Any>", """check(tipo == "frio" || pedidos.first().icy)
    val campos = mutableListOf<Any>"""))
adaptar("serie.py", ("+ [(50,", """+ [(50, "abertura", "semCorpoInicial")]
         + [(50,"""))
adaptar("executar.sh",
        ("PromocaoTest.kt PrefixoTest.kt", "PromocaoTest.kt PrefixoTest.kt IntegradoTest.kt"),
        ("MediaHttpBudgetBorrow,Prefixo}Test", "MediaHttpBudgetBorrow,Prefixo,Integrado}Test"),
        ('python3 -B analise.py "$1"', 'python3 -B analise.py "$1" --integrado'))

# O leitor mais recente só faz esta leitura se a origem é uma ficha
# no início do filme. O adaptador configura o mesmo estado da aplicação.
if "var fichaDoInicio = false" in Path("M/OrigemPlayer.kt").read_text():
    for lado in "ABM":
        corpo = "origem.fichaDoInicio = ativa" if lado == "M" else "Unit"
        Path(lado, "Ficha.kt").write_text(
            "package space.nuvio.nativelegacy\n"
            "internal fun marcarFicha(origem: OrigemPlayer, ativa: Boolean) { " + corpo + " }\n")
    adaptar("MedirMkv.kt", ("val leitor = origem.createDataSource()", """marcarFicha(origem, tipo != "frio")
    val leitor = origem.createDataSource()"""))
    adaptar("serie.py", ('(650, "abertura", "normal"),', '(650, "abertura", "normal"), (650, "lido", "normal"),'))
    adaptar("executar.sh", (" --integrado", " --ficha"))
elif "fun fimMkv(" not in Path("M/HttpPreparo.kt").read_text():
    adaptar("serie.py", ('+ [(50, "abertura", "semCorpoInicial")]', ''))
    adaptar("executar.sh", (" --integrado", " --somente-abertura"))
