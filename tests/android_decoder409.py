#!/usr/bin/env python3
"""Executa os corpos reais de abrirMain/onPlayerError em JVM com fila e relogio controlados.
A compilacao integral contra Media3 e coberta por cacheboost_android.py.
"""
from pathlib import Path
import os
import subprocess
import sys
import tempfile
import zipfile

root = Path(__file__).resolve().parents[1]
source = (root / 'android/app/src/main/java/space/nuvio/nativelegacy/NvPlayer.kt').read_text()

def bloco(inicio):
    start = source.index(inicio, source.index('    private fun ouvinte(')) if inicio.strip().startswith('override fun onPlayerError') else source.index(inicio)
    paren = source.index('(', start)
    depth, cursor = 1, paren + 1
    while depth:
        depth += (source[cursor] == '(') - (source[cursor] == ')')
        cursor += 1
    brace = source.index('{', cursor)
    depth, end = 1, brace + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]

abrir = bloco('    private fun abrirMain(')
# Mantem espera, inicializacao do ganho e publicacao do player reais;
# substitui somente a construcao Android/Media3 pelos doubles abaixo.
prefixo = abrir.split('        novaSuperficie(act)')[0]
abrir = (prefixo
         + '        urlAtual = url; cabAtual = cabecalhos; inicioAtualMs = inicioMs\n'
         + '        geracaoNative = geracao; fracaoAtual = fracao; abriuEm = SystemClock.elapsedRealtime()\n'
         + '        if (!reabrindo) { retentou = false; preferirFfmpegAudio = false }\n'
         + '        val p = ExoPlayer(emptyList())\n'
         + '        player = p; processador = GanhoAudioProcessor(); aplicarGanho()\n'
         + '        ' + abrir[abrir.index('                p.playWhenReady ='):abrir.index('                p.prepare()')].strip() + '\n'
         + '        criados.add(url)\n    }')
erro = bloco('        override fun onPlayerError(')
# Recovery/limited-live branches have separate fixtures; retain decoder retry here.
a = erro.index('            val status =')
b = erro.index('            val tipo =', a)
erro = erro[:a] + erro[b:]
liberar = bloco('    private fun liberarEmFundo(').replace('Handler(p.applicationLooper).post(corpo)', 'Thread(corpo).start()')
fixture = r'''
import space.nuvio.nativelegacy.GanhoMath
import androidx.media3.datasource.DataSourceException
import androidx.media3.datasource.HttpDataSource
import androidx.media3.exoplayer.audio.AudioSink
import androidx.media3.exoplayer.mediacodec.MediaCodecDecoderException
import androidx.media3.exoplayer.source.MergingMediaSource
import java.util.concurrent.atomic.AtomicInteger
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
object C { const val TRACK_TYPE_UNKNOWN = -1; const val TRACK_TYPE_AUDIO = 1; const val TRACK_TYPE_VIDEO = 2 }
object Player { interface Listener { fun onPlayerError(error: PlaybackException) } }
object AudioFeedDiagnostics { fun resetContinuity() {} }
object SystemClock { var agora = 100L; fun elapsedRealtime() = agora }
object Log {
    val linhas = mutableListOf<String>()
    fun i(t: String, s: String) { linhas.add(s) }
    fun w(t: String, s: String) { linhas.add(s) }
}
open class PlaybackException(val errorCode: Int) : Exception() {
    val errorCodeName = "decoder"; override val message = "fixture"
    companion object { const val ERROR_CODE_DECODER_INIT_FAILED = 4001; const val ERROR_CODE_DECODING_FAILED = 4003 }
}
class ExoPlaybackException(code: Int, val rendererIndex: Int, val type: Int = TYPE_RENDERER) : PlaybackException(code) {
    val rendererName = "fixture"
    companion object { const val TYPE_RENDERER = 1; const val TYPE_UNEXPECTED = 2 }
}
class ExoPlayer(val tipos: List<Int>) {
    var playWhenReady = false
    var volume = 1f
    val rendererCount get() = tipos.size
    fun getRendererType(i: Int) = tipos[i]
    val currentPosition = 0L
    val entrouRelease = CountDownLatch(1)
    val continuarRelease = CountDownLatch(1)
    var fioRelease: Thread? = null
    fun stop() {}
    fun release() {
        fioRelease = Thread.currentThread()
        entrouRelease.countDown()
        check(continuarRelease.await(2, TimeUnit.SECONDS))
    }
}
class FrameLayout { fun removeView(sv: SurfaceView) {} }
class HttpPreparo { fun adotar() = true }
class Recursos { val httpPreparo: HttpPreparo? = HttpPreparo() }
class Preparo(val rede: Long, val proximo: Boolean = true) { val recursos: Recursos? = Recursos() }
class SurfaceView { val parent: Any? = FrameLayout() }
class GanhoAudioProcessor { var ganho = 1f }
class Fila {
    data class Item(val quando: Long, val r: Runnable)
    val itens = mutableListOf<Item>()
    fun post(r: Runnable) { postDelayed(r, 0) }
    fun postDelayed(r: Runnable, ms: Long) { itens.add(Item(SystemClock.agora + ms, r)) }
    fun ate(fim: Long) {
        while (itens.any { it.quando <= fim }) {
            val i = itens.minBy { it.quando }; itens.remove(i)
            SystemClock.agora = i.quando; i.r.run()
        }
        SystemClock.agora = fim
    }
}
object Fixture {
    var redeLivre = 1L
    var descartados = 0
    fun soltarRecursosPreparo(r: Any) { descartados++ }
    var limitedNext = false; var limitedSession = false
    var doadorDaAbertura: Any? = null; var doadorProximo: Any? = null
    var doadorPendente: Any? = null; var doadorPedido: Any? = null
    fun doadorSaiu(motivo: String) { error("unexpected donor failure: $motivo") }
    var volumePct = 100
    var thumbnailIncidentCause = ""; var thumbnailIncidentAtMs = -1L
    const val TAG = "NvPlayer"; const val EV_ERRO = 5; const val EV_PAUSADO = 3; const val RETRY_DECODER_MS = 5000L
    val principal = Fila(); var activity: Any? = Any()
    val pedidos = AtomicInteger(1); var pedidoAtivo = 1
    val liberacoesEmCurso = AtomicInteger(); var semRecriar = true
    var releaseMs = 0L; var releases = 0; val criados = mutableListOf<String>()
    var sessao = 1; var abriuEm = 0L; var retentou = true
    var preferirFfmpegAudio = false
    var urlAtual = "url"; var cabAtual = ""; var inicioAtualMs = 0; var geracaoNative = 0; var fracaoAtual = 0
    var player: ExoPlayer? = null; var evento = -99
    var pausaPedida = false
    var ganhoPct = 100; var processador: GanhoAudioProcessor? = null
    fun atual(minha: Int) = minha == sessao && pedidoAtivo == pedidos.get()
    var superficie: SurfaceView? = null
    fun semTravaDeFio(p: ExoPlayer) {}
    fun confirmarRetomada(g: Int, a: Boolean) {}
    fun afrAplicar() {}
    val eventos = mutableListOf<Int>()
    var ultimaGeracaoErro = -1
    fun ev(t: Int, a: Int = 0, b: Int = 0) { evento = b; eventos.add(t) }
    fun evErro(geracao: Int, cod: Int, tipo: Int) { ultimaGeracaoErro = geracao; ev(EV_ERRO, cod, tipo) }
    fun nativeErroTexto(texto: String) {}
    fun liberar() {
        releases++; sessao++
        player = null; processador = null
        if (releaseMs > 0) {
            liberacoesEmCurso.incrementAndGet()
            principal.postDelayed({ liberacoesEmCurso.decrementAndGet() }, releaseMs)
        }
    }
    CAUSE_FIELDS
    ABRIR
    GANHO
    APLICAR_GANHO
    PAUSAR
    LIBERAR_EM_FUNDO
    fun descartar(p: ExoPlayer, sv: SurfaceView?) { liberarEmFundo(p, sv) }
    fun ouvinte(minha: Int) = object : Player.Listener {
        private val minhaGeracao = geracaoNative
        ERRO
    }
    fun abrir(u: String) { abrirMain(u, "", false, 0, 0, pedidos.get()) }
    fun abrirPreparada(u: String) { abrirMain(u, "", false, 0, 0, pedidos.get(), preparada = Preparo(redeLivre), pausado = true) }
    fun reset() {
        principal.itens.clear(); SystemClock.agora = 100; pedidos.set(1); pedidoAtivo = 1
        liberacoesEmCurso.set(0); criados.clear(); releases = 0; semRecriar = true; releaseMs = 0
        Log.linhas.clear(); eventos.clear(); activity = Any(); ganhoPct = 100; player = null; processador = null
        evento = -99; preferirFfmpegAudio = false; geracaoNative = 0; ultimaGeracaoErro = -1
    }
}
fun main(args: Array<String>) {
    val f = Fixture
    if (args[0] == "descarte") {
        f.reset()
        val p = ExoPlayer(emptyList())
        try {
            f.descartar(p, SurfaceView())
            check(p.entrouRelease.await(2, TimeUnit.SECONDS)) { "release nao iniciou" }
            check(p.fioRelease !== Thread.currentThread()) { "release bloqueou o fio da UI" }
            check(f.liberacoesEmCurso.get() == 1) { "descarte bloqueado deve permanecer em curso" }
        } finally {
            p.continuarRelease.countDown()
            p.fioRelease?.join(2000)
        }
        check(f.liberacoesEmCurso.get() == 0)
        check(f.principal.itens.size == 1) { "superficie deve sair na UI depois do descarte" }
        f.principal.ate(SystemClock.agora)
        println("PASS descarte: release bloqueado fora da UI; contador e superficie apos terminar")
        return
    }
    if (args[0] == "audio-fallback") {
        for (code in listOf(4001, 4003)) {
            f.reset(); f.abrir("same-source")
            f.player = ExoPlayer(listOf(C.TRACK_TYPE_VIDEO, C.TRACK_TYPE_AUDIO))
            SystemClock.agora = 6100 // Past the old five-second retry window.
            val old = f.ouvinte(f.sessao)
            old.onPlayerError(ExoPlaybackException(code, 1))
            check(f.preferirFfmpegAudio && f.evento == -99)
            f.principal.ate(6500)
            check(f.criados == listOf("same-source", "same-source"))
            check(f.preferirFfmpegAudio)
            f.player = ExoPlayer(listOf(C.TRACK_TYPE_VIDEO, C.TRACK_TYPE_AUDIO))
            f.ouvinte(f.sessao).onPlayerError(ExoPlaybackException(code, 1))
            check(f.evento == C.TRACK_TYPE_AUDIO && f.principal.itens.isEmpty())
            f.abrir("next-source"); check(!f.preferirFfmpegAudio)
            old.onPlayerError(ExoPlaybackException(code, 1))
            check(!f.preferirFfmpegAudio)
        }
        println("PASS audio fallback: late 4001/4003 retry once, same URL, reset on next source, stale callback ignored")
        return
    }
    if (args[0] == "renderer") {
        f.preferirFfmpegAudio = true // Fallback already exhausted; check native error routing.
        // Ordem invertida: o indice do renderer NAO e o tipo.
        f.player = ExoPlayer(listOf(C.TRACK_TYPE_AUDIO, C.TRACK_TYPE_VIDEO))
        val ouv = f.ouvinte(f.sessao)
        for (code in listOf(4001, 4003, 4004, 4005)) {
            ouv.onPlayerError(ExoPlaybackException(code, 0))
            check(f.evento == C.TRACK_TYPE_AUDIO) { "P2 erro audio $code enviado como renderer=${f.evento}" }
            ouv.onPlayerError(ExoPlaybackException(code, 1))
            check(f.evento == C.TRACK_TYPE_VIDEO)
        }
        ouv.onPlayerError(PlaybackException(4003)); check(f.evento == C.TRACK_TYPE_UNKNOWN)
        ouv.onPlayerError(ExoPlaybackException(4003, 99)); check(f.evento == C.TRACK_TYPE_UNKNOWN)
        ouv.onPlayerError(ExoPlaybackException(4003, 1, 0)); check(f.evento == C.TRACK_TYPE_UNKNOWN)
        // Mesmo pedido, sessao nova: o listener guarda a sessao em que nasceu.
        f.sessao++; f.evento = -99
        ouv.onPlayerError(ExoPlaybackException(4003, 1)); check(f.evento == -99)
        val novo = f.ouvinte(f.sessao)
        novo.onPlayerError(ExoPlaybackException(4003, 1)); check(f.evento == C.TRACK_TYPE_VIDEO)
        f.pedidos.incrementAndGet(); f.evento = -99
        novo.onPlayerError(ExoPlaybackException(4003, 1)); check(f.evento == -99)
        check(Log.linhas.any { it.contains("renderer=audio") && it.contains("loadMs=") })
        check(Log.linhas.any { it.contains("renderer=video") })
        // Geracao capturada no ouvinte de A nao muda mesmo se geracaoNative avancar para B.
        f.reset(); f.preferirFfmpegAudio = true
        f.geracaoNative = 10; f.player = ExoPlayer(listOf(C.TRACK_TYPE_VIDEO))
        val ouvA = f.ouvinte(f.sessao)
        f.geracaoNative = 11
        ouvA.onPlayerError(ExoPlaybackException(4003, 0))
        check(f.ultimaGeracaoErro == 10) { "geracao do erro vazou para B: ${f.ultimaGeracaoErro}" }
        f.pedidos.incrementAndGet(); f.evento = -99; f.ultimaGeracaoErro = -1
        ouvA.onPlayerError(ExoPlaybackException(4003, 0))
        check(f.evento == -99 && f.ultimaGeracaoErro == -1) { "callback obsoleto emitiu erro" }
        println("PASS renderer: audio/video/desconhecido, 4 codigos e callback obsoleto")
        return
    }
    if (args[0] == "pausa") {
        f.reset(); f.releaseMs = 600; f.abrir("pausada"); f.pausar(1)
        f.principal.ate(725)
        check(f.player != null && f.player?.playWhenReady == false) { "pausa perdida na abertura adiada" }
        check(f.eventos == listOf(f.EV_PAUSADO)) { "abertura adiada nao confirmou pausa: ${f.eventos}" }
        if (args.size > 1) java.io.File(args[1]).writeText(f.eventos.joinToString("\n", postfix = "\n"))
        f.abrir("nova"); f.principal.ate(1400)
        check(f.player?.playWhenReady == true) { "pausa vazou para fonte nova" }
        f.reset(); f.releaseMs = 600; f.abrir("alternada"); f.pausar(1); f.pausar(0)
        f.principal.ate(725); check(f.player?.playWhenReady == true)
        check(f.eventos.isEmpty()) { "retomar durante a espera emitiu pausa" }
        println("PASS pausa: abertura adiada confirma pausa; retomar/nova fonte nascem tocando")
        return
    }
    if (args[0] == "retry-pausa") {
        for (code in listOf(4001, 4003)) for (espera in listOf(0L, 600L)) {
            f.reset(); f.releaseMs = espera; f.abrir("reconectada")
            f.principal.ate(725); f.pausar(1); f.principal.ate(725)
            // Estado da abertura real, omitido junto da construcao Android acima.
            f.urlAtual = "reconectada"; f.abriuEm = SystemClock.agora; f.retentou = false
            val anterior = f.player
            f.ouvinte(f.sessao).onPlayerError(PlaybackException(code))
            f.principal.ate(1124)
            check(f.player === anterior && f.player?.playWhenReady == false)
            f.principal.ate(1800)
            check(f.criados == listOf("reconectada", "reconectada") && f.player !== anterior)
            check(f.pausaPedida && f.player?.playWhenReady == false) {
                "P2 pausa perdida no retry $code (release=${espera}ms): playWhenReady=${f.player?.playWhenReady}"
            }
            check(f.eventos.last() == f.EV_PAUSADO) { "retry nao confirmou pausa" }
            f.pausar(0); f.principal.ate(1800)
            check(f.player?.playWhenReady == true) { "comando de retomar ignorado apos retry" }
            f.pausar(1); f.principal.ate(1800); f.abrir("nova"); f.principal.ate(2500)
            check(!f.pausaPedida && f.player?.playWhenReady == true) { "pausa vazou para abertura nova" }
        }
        println("PASS retry-pausa: 4001/4003 preservam pausa com/sem espera; retomar e abertura nova tocam")
        return
    }
    if (args[0] == "ganho") {
        for (pct in listOf(50, 150)) {
            f.reset(); f.releaseMs = 600; f.abrir("nova")
            check(f.player == null && f.processador == null)
            f.ganho(pct); f.principal.ate(100)
            check(f.ganhoPct == pct && f.player == null && f.processador == null)
            f.principal.ate(725)
            check(f.player?.volume == GanhoMath.volumePlayer(pct) &&
                  f.processador?.ganho == GanhoMath.reforco(pct)) {
                "P2 ganho($pct) perdido no release: volume=${f.player?.volume}, reforco=${f.processador?.ganho}"
            }
            // Nova abertura sem pedido de ganho continua usando o padrao 100%.
            f.abrir("seguinte"); f.principal.ate(1400)
            check(f.player?.volume == 1f && f.processador?.ganho == 1f)
        }
        println("PASS ganho: 50%/150% durante release aplicados ao novo player/processador; nova abertura em 100%")
        return
    }
    f.reset(); f.releaseMs = 600; f.abrirPreparada("rota")
    f.redeLivre = 0
    f.principal.ate(725)
    check(f.criados == listOf("rota") && f.descartados == 1 && f.releases == 1)
    check(f.player?.playWhenReady == false) { "network change bypassed lobby pause" }
    f.reset(); f.releaseMs = 600; f.abrir("nova")
    check(f.criados.isEmpty()) { "player novo criado antes do release anterior" }
    f.principal.ate(699); check(f.criados.isEmpty())
    f.principal.ate(725); check(f.criados == listOf("nova") && f.releases == 1)
    check(Log.linhas.any { it.contains("[player] esperou o release anterior 600 ms") })
    f.reset(); f.releaseMs = 5000; f.abrir("prazo")
    f.principal.ate(3099); check(f.criados.isEmpty())
    f.principal.ate(3100); check(f.criados == listOf("prazo") && f.releases == 1)
    f.reset(); f.releaseMs = 600; f.abrir("cancelada"); f.pedidos.incrementAndGet()
    f.principal.ate(4000); check(f.criados.isEmpty())
    f.reset(); f.releaseMs = 600; f.abrir("velha"); f.pedidos.incrementAndGet(); f.abrir("ultima")
    f.principal.ate(1000); check(f.criados == listOf("ultima"))
    f.reset(); f.releaseMs = 600; f.abrir("encerrada"); f.activity = null; f.pedidos.incrementAndGet()
    f.principal.ate(4000); check(f.criados.isEmpty())
    f.reset(); f.semRecriar = false; f.releaseMs = 5000; f.abrir("TCL")
    check(f.criados == listOf("TCL"))
    f.reset(); f.abrir("primeira"); check(f.criados == listOf("primeira"))
    println("PASS release: espera, prazo 3s, cancelamento, substituicao, encerramento e TCL")
}
'''.replace('CAUSE_FIELDS', bloco('    private fun camposErroCausa(')).replace('ABRIR', abrir).replace('ERRO\n', erro + '\n').replace(
    'APLICAR_GANHO', bloco('    private fun aplicarGanho(')).replace(
    '    GANHO\n', bloco('    @JvmStatic fun ganho(') + '\n').replace(
    '    PAUSAR\n', bloco('    @JvmStatic fun pausar(') + '\n').replace(
    '    LIBERAR_EM_FUNDO\n', liberar + '\n')
cache = Path.home() / '.gradle/caches/modules-2/files-2.1'
def jar(group, artifact, version):
    return str(next((cache / group / artifact / version).glob('*/*.jar')))
stdlib = jar('org.jetbrains.kotlin', 'kotlin-stdlib', '2.0.21')
classpath = ':'.join([jar('org.jetbrains.kotlin', 'kotlin-compiler-embeddable', '2.0.21'), stdlib,
    jar('org.jetbrains.kotlin', 'kotlin-script-runtime', '2.0.21'),
    jar('org.jetbrains.intellij.deps', 'trove4j', '1.0.20200330'),
    jar('org.jetbrains.kotlinx', 'kotlinx-coroutines-core-jvm', '1.6.4'),
    jar('org.jetbrains', 'annotations', '13.0')])
java = os.environ.get('NUVIO_TEST_JAVA') or str(next((Path.home() / '.local/jdks').glob('jdk-17*/Contents/Home/bin/java')))
with tempfile.TemporaryDirectory(prefix='nuvio-decoder409-') as tmp:
    tmp = Path(tmp); file = tmp / 'DecoderFixture.kt'; file.write_text(fixture)
    sdk = Path(os.environ.get('ANDROID_HOME', str(Path.home() / 'Library/Android/sdk'))) / 'platforms/android-35/android.jar'
    deps = [stdlib, str(sdk)]
    for name in ('media3-common', 'media3-datasource', 'media3-exoplayer', 'media3-decoder'):
        aar = next(cache.glob(f'androidx.media3/{name}/1.8.0/*/*.aar'))
        dst = tmp / f'{name}.jar'
        with zipfile.ZipFile(aar) as z:
            dst.write_bytes(z.read('classes.jar'))
        deps.append(str(dst))
    deps = os.pathsep.join(deps)
    subprocess.run([java, '-cp', classpath, 'org.jetbrains.kotlin.cli.jvm.K2JVMCompiler',
                    '-no-stdlib', '-no-reflect', '-nowarn', '-classpath', deps,
                    '-jvm-target', '17', '-d', str(tmp / 'classes'), str(file),
                    str(root / 'android/app/src/main/java/space/nuvio/nativelegacy/GanhoMath.kt')], check=True)
    failed = 0
    for case in ('audio-fallback', 'renderer', 'release', 'descarte', 'ganho', 'pausa', 'retry-pausa'):
        output = sys.argv[2:3] if case == 'pausa' and sys.argv[1:2] == ['--pausa-eventos'] else []
        failed += subprocess.run([java, '-cp', f'{tmp / "classes"}:{deps}', 'DecoderFixtureKt', case, *output]).returncode != 0
    raise SystemExit(bool(failed))
