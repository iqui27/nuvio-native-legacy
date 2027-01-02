"""Local synthetic Android audio/video-offset bench.

Compiles the real patched Android/Kotlin player against android-35 + Media3
1.8.0, then executes the real AudioVideoSyncOffset helper on the JVM and
measures the resulting change in Media3's frame early-time equation. No device,
network, account or UI.
"""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parent.parent
kt = root / 'android/app/src/main/java/space/nuvio/nativelegacy'
src = (root / 'tests/streamfit_passiva_android.py').read_text()
prelude = src[:src.index('with tempfile.TemporaryDirectory')]
exec(compile(prelude, 'streamfit_passiva_android.py', 'exec'))

with tempfile.TemporaryDirectory(prefix='nuvio-avoffset-', dir=os.environ.get('TMPDIR')) as tmp0:
    tmp = Path(tmp0)
    deps = compile_player(tmp)
    replay = tmp / 'Replay.kt'
    replay.write_text(r'''
import space.nuvio.nativelegacy.AudioVideoSyncOffset
import space.nuvio.nativelegacy.SaidaAtrasoAudio
import space.nuvio.nativelegacy.pcm
import androidx.media3.exoplayer.audio.AudioSink.AudioTrackConfig
import android.media.AudioFormat

fun testarSaida() {
    fun config(encoding: Int, tunneling: Boolean = false, offload: Boolean = false) =
        AudioTrackConfig(encoding, 48000, 12, tunneling, offload, 4096)
    val saida = SaidaAtrasoAudio()
    val pcm = config(AudioFormat.ENCODING_PCM_16BIT)
    val eventos = mutableListOf<AudioTrackConfig?>()
    saida.iniciar(pcm)
    saida.liberar()
    saida.adotar { eventos.add(it) }
    check(eventos.isEmpty()) // preparo liberado antes da adocao
    saida.iniciar(pcm)
    saida.iniciar(pcm)
    saida.liberar() // retorno atrasado da primeira faixa
    check(eventos == listOf(pcm, pcm) && pcm.pcm)
    saida.liberar()
    check(eventos == listOf(pcm, pcm, null))

    val preparo = SaidaAtrasoAudio()
    val ac3 = config(AudioFormat.ENCODING_AC3)
    preparo.iniciar(pcm)
    preparo.iniciar(ac3)
    eventos.clear()
    preparo.adotar { eventos.add(it) }
    preparo.liberar()
    check(eventos == listOf(ac3) && !ac3.pcm)
    preparo.iniciar(pcm)
    preparo.liberar()
    check(eventos == listOf(ac3, pcm))
    preparo.liberar()
    check(eventos.last() == null)

    val offload = config(AudioFormat.ENCODING_PCM_16BIT, offload = true)
    val tunel = config(AudioFormat.ENCODING_PCM_16BIT, tunneling = true)
    preparo.iniciar(offload)
    preparo.iniciar(tunel)
    preparo.liberar()
    check(eventos.takeLast(2) == listOf(offload, tunel))
    preparo.liberar()
    check(eventos.last() == null)
}

// Same equation as Media3 1.8.0 VideoFrameReleaseControl.calculateEarlyTimeUs,
// without the elapsed-loop correction because that term is identical in paired
// measurements and cancels in the difference.
fun earlyUs(framePtsUs: Long, positionUs: Long, speed: Float): Long =
    ((framePtsUs - positionUs) / speed.toDouble()).toLong()

fun medir(delayMs: Int, speed: Float): Triple<Long, Long, Long> {
    val pos = 10_000_000L
    val pts = 10_100_000L
    val shifted = AudioVideoSyncOffset.positionUs(pos, delayMs, speed)
    val base = earlyUs(pts, pos, speed)
    val ajustado = earlyUs(pts, shifted, speed)
    return Triple(base, ajustado, ajustado - base)
}

fun main() {
    testarSaida()
    val zero = medir(0, 1f)
    val positivo = medir(150, 1f)
    val negativo = medir(-150, 1f)
    val volta = medir(0, 1f)
    check(zero.first == 100_000L) { "base ${zero.first}" }
    check(zero.second == zero.first && zero.third == 0L) { "zero nao e identidade: $zero" }
    check(positivo.third == -150_000L) { "+150 ms: $positivo" }
    check(negativo.third == 150_000L) { "-150 ms: $negativo" }
    check(volta == zero) { "reversao: $volta vs $zero" }
    println("speed=1.0 baseEarlyUs=${zero.first} +150msDeltaUs=${positivo.third} -150msDeltaUs=${negativo.third} volta=$volta")
    val rapido = medir(150, 2f)
    check(rapido.third == -150_000L) { "speed=2 wall-clock delta: $rapido" }
    println("speed=2.0 +150msDeltaUs=${rapido.third} (media shift escalado, efeito em parede preservado)")
    println("android_audiooffset_local: PASS")
}
''')
    classpath = os.pathsep.join(map(str, [*deps, tmp / 'app']))
    kotlinc([kt / 'Hdr10PlusVideoRenderer.kt', kt / 'SaidaAtrasoAudio.kt', replay], tmp / 'replay', classpath)
    subprocess.run([java, '-cp', os.pathsep.join((str(tmp / 'replay'), classpath)), 'ReplayKt'], check=True)
