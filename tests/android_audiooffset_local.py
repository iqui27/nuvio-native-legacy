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
    // Regressao do fim de video: com o ajuste deslocando o dreno de quadros o
    // progresso reportado nao pode exceder duracao conhecida; ao vivo, duracao
    // desconhecida e o caminho sem ajuste ficam bit a bit iguais.
    val fim = 60_000_000L / 1000L  // 60 s em ms
    val alem = fim + 4_000L        // dreno esticado alem do fim nominal
    val TIME_UNSET = Long.MIN_VALUE + 1
    fun rep(pos: Long, dur: Long, live: Boolean, exp: Boolean, atraso: Int) =
        AudioVideoSyncOffset.posicaoUiSincronizada(pos, dur, live, exp, atraso)
    check(rep(alem, fim, false, true, -150) == fim) { "fim com -150 ms passou da duracao" }
    check(rep(alem, fim, false, true, 150) == fim) { "fim com +150 ms passou da duracao" }
    check(rep(alem, fim, false, true, 0) == alem) { "sem ajuste nao e o valor original" }
    check(rep(alem, fim, false, false, -150) == alem) { "experimento desligado alterou" }
    check(rep(alem, fim, true, true, -150) == alem) { "ao vivo nao pode ser tocado" }
    check(rep(alem, TIME_UNSET, false, true, -150) == alem) { "duracao desconhecida tocada" }
    check(rep(alem, -1L, false, true, -150) == alem) { "duracao invalida tocada" }
    check(rep(fim - 1_000L, fim, false, true, -150) == fim - 1_000L) { "posicao normal alterada" }
    println("fim-de-video: ajuste ativo limita na duracao; sem ajuste/ao vivo/desconhecida preservados")
    println("android_audiooffset_local: PASS")
}
''')
    classpath = os.pathsep.join(map(str, [*deps, tmp / 'app']))
    kotlinc([kt / 'Hdr10PlusVideoRenderer.kt', replay], tmp / 'replay', classpath)
    subprocess.run([java, '-cp', os.pathsep.join((str(tmp / 'replay'), str(stdlib))), 'ReplayKt'], check=True)
