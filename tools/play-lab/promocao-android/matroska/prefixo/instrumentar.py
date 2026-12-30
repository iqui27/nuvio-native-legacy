"""Amplia os controles da bancada sem modificar o parser nem os leitores A e B."""
from pathlib import Path


def alterar(nome, mudancas):
    arquivo = Path(nome)
    texto = arquivo.read_text()
    for de, para in mudancas:
        if texto.count(de) != 1:
            raise RuntimeError(f"Recorte ambíguo em {nome}")
        texto = texto.replace(de, para)
    arquivo.write_text(texto)


alterar("Medir.kt", [
    ("class Pedido(val inicio: Long,", "class Pedido(val inicio: Long, val solicitado: Long,"),
    ("val janela: Int)", "val janela: Int, val perfil: String)"),
    ("val fim = minOf(TOTAL - 1, faixa?.substringAfter('-')?.toLongOrNull() ?: TOTAL - 1)",
     """val solicitado = faixa?.substringAfter('-')?.toLongOrNull() ?: TOTAL - 1
        val fim = minOf(TOTAL - 1, solicitado)
        val anunciar = if (perfil == "eco") solicitado else fim"""),
    ("val pedido = Pedido(inicio, System.nanoTime())",
     "val pedido = Pedido(inicio, solicitado, System.nanoTime())"),
    ("bytes $inicio-$fim/$TOTAL", "bytes $inicio-$anunciar/$TOTAL"),
    ("val n = minOf(PACOTE.toLong(), comprimento - pedido.enviados).toInt()",
     """val pausa = faixa == null && perfil.startsWith("pausa")
                val limite = if (pausa && pedido.enviados == 0L) perfil.drop(5).toInt() else PACOTE
                val n = minOf(limite.toLong(), comprimento - pedido.enviados).toInt()
                if (pausa && pedido.enviados > 0L) aguardar(t + 700_000_000L)"""),
    ("val pacote = Midia.pacote(inicio + pedido.enviados, n)",
     """val pacote = Midia.pacote(inicio + pedido.enviados, n)
                if (perfil == "invalido" && inicio + pedido.enviados == 0L) pacote[0] = 0"""),
    ("aguardar(t + pedido.enviados * 1_000_000_000 / TAXA)",
     """val taxa = if (perfil == "lento") TAXA / 16 else TAXA
                aguardar(t + pedido.enviados * 1_000_000_000 / taxa)"""),
])
alterar("MedirMkv.kt", [
    ("import androidx.media3.datasource.DefaultHttpDataSource", "import androidx.media3.datasource.*"),
    ("private fun ensaio(atraso: Int, tipo: String): String {",
     """internal class Contador : TransferListener {
    var chamadas = 0
    var serial = 0
    var fisicos = 0
    var abertos = 0
    override fun onTransferInitializing(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) = Unit
    override fun onTransferStart(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) { abertos++ }
    override fun onTransferEnd(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean) { abertos-- }
    override fun onBytesTransferred(source: DataSource, dataSpec: DataSpec, isNetwork: Boolean, bytesTransferred: Int) {
        fisicos += bytesTransferred
        if (source is DefaultHttpDataSource) { chamadas++; serial += bytesTransferred }
    }
}

private fun ensaio(atraso: Int, tipo: String, perfil: String): String {"""),
    ("Servidor(atraso * 1_000_000L, janela)", "Servidor(atraso * 1_000_000L, janela, perfil)"),
    ("val leitor = origem.createDataSource()", """val leitor = origem.createDataSource()
    val contagem = Contador()
    leitor.addTransferListener(contagem)
    var estado = "ok" """.rstrip()),
    ("carga.get(15, TimeUnit.SECONDS)", """try {
            carga.get(15, TimeUnit.SECONDS)
        } catch (falha: java.util.concurrent.ExecutionException) {
            val erro = falha.cause
            if (perfil != "eco" || erro !is java.io.IOException) throw falha
            estado = erro.javaClass.simpleName
        }"""),
    ("ex.tamanho, ex.hash,", 'ex.tamanho, ex.hash ?: "semamostra",'),
    ('pedidos.filter { it.instante <= ex.fim[2] }.joinToString("_") { it.inicio.toString() }))',
     """pedidos.filter { ex.fim[2] == 0L || it.instante <= ex.fim[2] }.joinToString("_") { it.inicio.toString() },
        contagem.serial, contagem.chamadas, contagem.fisicos, contagem.abertos,
        pedidos.count { it.solicitado >= 5_490_455_272L }, estado))"""),
    ("val (atraso, tipo)", "val (atraso, tipo, perfil)"),
    ("println(ensaio(atraso.toInt(), tipo))", "println(ensaio(atraso.toInt(), tipo, perfil))"),
])
