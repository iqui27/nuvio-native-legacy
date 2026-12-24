package space.nuvio.nativelegacy.audiosync

/**
 * Spreads a background read of media over a time budget, so the interface next to it keeps its
 * frames: [passo] rests after each sample for as long as the rest of the plan still fits in
 * [alvoMs] (counted from the creation). A slow network leaves less rest; past the budget there is none.
 *
 * Android wakes a sleeping background thread up to about 40 ms late, so what a rest overshot is
 * given back ([FOLGA_MS]); a longer stall is not made up for in one burst.
 */
internal class Compasso(
    private val alvoMs: Long,
    private val agora: () -> Long,
    private val dormir: (Long) -> Unit,
) {
    private val inicio = agora()
    private var faltaUs = 0L
    private var ultimoUs = SEM_TEMPO
    private var vence = inicio.toDouble()

    /** All the media this job may still have to read. */
    fun planejar(mediaUs: Long) { faltaUs = mediaUs }

    /** The next sample is of another stretch: the jump to it is not media read. */
    fun trecho() { ultimoUs = SEM_TEMPO }

    /** The read got to [tUs]; rests what is due and returns how long that took, in ms. */
    fun passo(tUs: Long): Long {
        val antes = ultimoUs
        if (antes == SEM_TEMPO || tUs > antes) ultimoUs = tUs
        if (antes == SEM_TEMPO || tUs <= antes) return 0L
        val lidoUs = tUs - antes
        faltaUs = (faltaUs - lidoUs).coerceAtLeast(0L)
        val t = agora()
        val sobra = inicio + alvoMs - t
        if (sobra <= 0L) return 0L
        val msPorUs = minOf(sobra.toDouble() / (faltaUs + lidoUs), 1.0 / (RITMO_MIN * 1000.0))
        vence = maxOf(vence, (t - FOLGA_MS).toDouble()) + minOf(lidoUs, MAX_PASSO_US) * msPorUs
        val descanso = (vence - t).toLong()
        if (descanso < MIN_DESCANSO_MS) return 0L
        dormir(descanso)
        return agora() - t
    }

    companion object {
        private const val SEM_TEMPO = Long.MIN_VALUE
        /** Never slower than this many times real time. */
        const val RITMO_MIN = 2.0
        private const val FOLGA_MS = 120L
        private const val MIN_DESCANSO_MS = 8L
        private const val MAX_PASSO_US = 1_000_000L
    }
}
