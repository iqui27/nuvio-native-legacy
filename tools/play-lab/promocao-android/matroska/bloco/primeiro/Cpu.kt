package space.nuvio.nativelegacy

import java.lang.management.ManagementFactory
import java.util.concurrent.CopyOnWriteArrayList
import java.util.concurrent.Executors
import java.util.concurrent.ThreadFactory
import java.util.concurrent.atomic.AtomicLong

/** Relógios da JVM de laboratório, sem dependência no APK ou medição da TV. */
internal object Cpu {
    private val bean = ManagementFactory.getThreadMXBean()
    private val aloc = bean as? com.sun.management.ThreadMXBean
    private val medirAloc: Boolean
    init {
        check(bean.isCurrentThreadCpuTimeSupported)
        if (!bean.isThreadCpuTimeEnabled) bean.isThreadCpuTimeEnabled = true
        check(bean.currentThreadCpuTime >= 0L)
        medirAloc = aloc != null && aloc.isThreadAllocatedMemorySupported
        aloc?.let { if (medirAloc && !it.isThreadAllocatedMemoryEnabled) it.isThreadAllocatedMemoryEnabled = true }
    }
    private fun memoria(): Long = if (medirAloc)
        aloc!!.getThreadAllocatedBytes(Thread.currentThread().id).also { check(it >= 0L) } else 0L

    private val coletar = CopyOnWriteArrayList<Thread>()
    private val cpuPool = AtomicLong()
    private val bytesPool = AtomicLong()
    private val alocados = AtomicLong()
    private var cpuLeitor = 0L
    private var bytesLeitor = 0L
    var leituras = 0
    var avisos = 0
    var esperas = 0
    var entregas = 0
    var repeticoes = 0
    var comparados = 0L
    var vetoresPrimeiro = 0
    var filaPico = 0
    var tetoVetores = 0
    fun enfileirar(fila: Int, bufferFora: Boolean) {
        filaPico = maxOf(filaPico, fila)
        tetoVetores = maxOf(tetoVetores, (fila + if (bufferFora) 1 else 0) * (4 shl 20))
    }
    fun iniciar() {
        check(coletar.all { !it.isAlive })
        coletar.clear()
        cpuPool.set(0)
        bytesPool.set(0)
        alocados.set(0)
        cpuLeitor = 0
        bytesLeitor = 0
        leituras = 0
        avisos = 0
        esperas = 0
        entregas = 0
        repeticoes = 0
        comparados = 0L
        vetoresPrimeiro = 0
        filaPico = 0
        tetoVetores = 0
    }

    fun vetor(n: Int): ByteArray {
        alocados.addAndGet(n.toLong())
        return ByteArray(n)
    }

    fun medir(leitor: Boolean, executar: () -> Unit) {
        val t = bean.currentThreadCpuTime
        val b = memoria()
        try { executar() }
        finally {
            val tempo = bean.currentThreadCpuTime - t
            val bytes = memoria() - b
            check(tempo >= 0 && bytes >= 0)
            if (leitor) {
                cpuLeitor = tempo
                bytesLeitor = bytes
            } else {
                cpuPool.addAndGet(tempo)
                bytesPool.addAndGet(bytes)
            }
        }
    }

    fun fabrica(): ThreadFactory {
        val padrao = Executors.defaultThreadFactory()
        return ThreadFactory { r ->
            padrao.newThread { medir(false) { r.run() } }.also { coletar.add(it) }
        }
    }

    fun concluir() {
        for (t in coletar) {
            t.join(5000)
            check(!t.isAlive)
        }
    }

    fun colunas() = listOf(cpuLeitor, cpuPool.get(), bytesLeitor, bytesPool.get(),
        if (medirAloc) 1 else 0, alocados.get(), coletar.size,
        leituras, avisos, esperas, entregas, repeticoes, comparados, vetoresPrimeiro, filaPico, tetoVetores)
}
