package space.nuvio.nativelegacy

import android.accessibilityservice.AccessibilityServiceInfo
import android.content.Context
import android.database.ContentObserver
import android.os.Handler
import android.os.Looper
import android.provider.Settings
import android.view.ViewGroup
import android.view.accessibility.AccessibilityManager

/**
 * Coloca o [SearchAccessibilityView] na janela SO enquanto ha leitor de tela.
 * Sem leitor nao existe view nenhuma: uma view a mais, mesmo vazia, pode mudar a
 * composicao de camadas da TV, e o nucleo C nao e assinado. Servicos que nao
 * falam (remapear botoes, por exemplo) nao contam. Tudo no fio da interface.
 */
internal class SearchAccessibilityHost(
    private val context: Context,
    private val parent: ViewGroup,
    private val subscribe: (Boolean) -> Unit,
    private val dispatch: (id: Int, activate: Boolean) -> Boolean,
) {
    private val manager = context.getSystemService(Context.ACCESSIBILITY_SERVICE) as AccessibilityManager
    private val handler = Handler(Looper.getMainLooper())
    private var view: SearchAccessibilityView? = null
    private val reavaliar = Runnable { atualizar() }
    private val stateListener = AccessibilityManager.AccessibilityStateChangeListener { atualizar() }
    private val touchListener = AccessibilityManager.TouchExplorationStateChangeListener { atualizar() }
    // Ligar um segundo servico nao muda o estado "ligado" do AccessibilityManager:
    // a lista de servicos habilitados e que avisa.
    private val observer = object : ContentObserver(handler) {
        override fun onChange(selfChange: Boolean) {
            handler.removeCallbacks(reavaliar)
            handler.postDelayed(reavaliar, 500)
        }
    }

    fun iniciar() {
        manager.addAccessibilityStateChangeListener(stateListener)
        manager.addTouchExplorationStateChangeListener(touchListener)
        context.contentResolver.registerContentObserver(
            Settings.Secure.getUriFor(Settings.Secure.ENABLED_ACCESSIBILITY_SERVICES), false, observer)
        atualizar()
    }

    fun encerrar() {
        handler.removeCallbacks(reavaliar)
        manager.removeAccessibilityStateChangeListener(stateListener)
        manager.removeTouchExplorationStateChangeListener(touchListener)
        context.contentResolver.unregisterContentObserver(observer)
        remover()
    }

    fun atualizar() {
        if (!haLeitor()) remover()
        else if (view == null) {
            val nova = SearchAccessibilityView(context, subscribe, dispatch)
            view = nova
            parent.addView(nova, ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT))
        }
    }

    fun publicar(botoes: List<SearchButton>) {
        view?.publish(botoes)
    }

    private fun remover() {
        view?.let { parent.removeView(it) }
        view = null
    }

    // TalkBack (Android TV) e VoiceView (Fire TV) se declaram como fala; braille
    // tambem le a tela. Exploracao por toque cobre o leitor no modo celular.
    private fun haLeitor(): Boolean = manager.isEnabled &&
        (manager.isTouchExplorationEnabled || manager.getEnabledAccessibilityServiceList(
            AccessibilityServiceInfo.FEEDBACK_SPOKEN or
                AccessibilityServiceInfo.FEEDBACK_BRAILLE).isNotEmpty())

    companion object {
        /** Le os registros de src/leitor_busca.h; linha torta e ignorada. */
        fun ler(dados: String): List<SearchButton> = dados.split('\n').mapNotNull { linha ->
            val c = linha.split('\t')
            if (c.size != 8) return@mapNotNull null
            val id = c[0].toIntOrNull() ?: return@mapNotNull null
            val borda = FloatArray(4)
            for (i in 0..3) borda[i] = (c[2 + i].toIntOrNull() ?: return@mapNotNull null) / 100000f
            SearchButton(id, c[6], c[7].ifEmpty { null }, c[1] == "1",
                borda[0], borda[1], borda[2], borda[3])
        }
    }
}
