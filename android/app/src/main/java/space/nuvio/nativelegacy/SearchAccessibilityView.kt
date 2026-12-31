package space.nuvio.nativelegacy

import android.content.Context
import android.graphics.Rect
import android.os.Bundle
import android.view.View
import android.view.accessibility.AccessibilityEvent
import android.view.accessibility.AccessibilityManager
import android.view.accessibility.AccessibilityNodeInfo
import android.view.accessibility.AccessibilityNodeProvider
import android.widget.Button
import kotlin.math.roundToInt

/** Same IDs and order as BuscaBotao. Bounds are fractions of the SDL viewport. */
internal data class SearchButton(
    val id: Int,
    val label: String,
    val value: String?,
    val focused: Boolean,
    val left: Float,
    val top: Float,
    val right: Float,
    val bottom: Float,
)

/**
 * Transparent sibling matching the SDL surface. SDL retains real D-pad focus.
 * The host subscribes only while requested and publishes an empty list when
 * another layer (including the system editor) owns input. All calls run on UI.
 */
internal class SearchAccessibilityView(
    context: Context,
    private val subscribe: (Boolean) -> Unit,
    private val dispatch: (id: Int, activate: Boolean) -> Boolean,
) : View(context) {
    private val manager = context.getSystemService(Context.ACCESSIBILITY_SERVICE) as AccessibilityManager
    private val listener = AccessibilityManager.AccessibilityStateChangeListener { setActive(it) }
    private var active = false
    private var buttons = emptyList<SearchButton>()
    private var readerFocus: Int? = null

    init {
        importantForAccessibility = IMPORTANT_FOR_ACCESSIBILITY_NO
    }

    override fun onAttachedToWindow() {
        super.onAttachedToWindow()
        manager.addAccessibilityStateChangeListener(listener)
        setActive(manager.isEnabled)
    }

    override fun onDetachedFromWindow() {
        manager.removeAccessibilityStateChangeListener(listener)
        setActive(false)
        super.onDetachedFromWindow()
    }

    private fun setActive(enabled: Boolean) {
        if (enabled == active) return
        if (!enabled) publish(emptyList())
        active = enabled
        subscribe(enabled)
    }

    fun publish(snapshot: List<SearchButton>) {
        if (!active || snapshot == buttons) return
        val previous = buttons.find { it.focused }?.id
        val focused = snapshot.find { it.focused }?.id
        if (snapshot.none { it.id == readerFocus }) changeReaderFocus(null)
        buttons = snapshot.toList()
        importantForAccessibility = if (buttons.isEmpty()) IMPORTANT_FOR_ACCESSIBILITY_NO
                                    else IMPORTANT_FOR_ACCESSIBILITY_YES
        sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED)
        if (focused != null && focused != previous) {
            if (readerFocus != null) changeReaderFocus(focused)
            announce(focused, AccessibilityEvent.TYPE_VIEW_FOCUSED)
        }
    }

    private fun changeReaderFocus(id: Int?) {
        if (readerFocus == id) return
        val old = readerFocus
        readerFocus = id
        old?.let { announce(it, AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUS_CLEARED) }
        id?.let { announce(it, AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUSED) }
    }

    private fun announce(id: Int, type: Int) {
        val button = buttons.find { it.id == id } ?: return
        val event = AccessibilityEvent.obtain(type).apply {
            setSource(this@SearchAccessibilityView, id)
            packageName = context.packageName
            className = Button::class.java.name
            contentDescription = button.label
            button.value?.takeIf { it.isNotEmpty() }?.let { text.add(it) }
            isEnabled = true
        }
        parent?.requestSendAccessibilityEvent(this, event)
    }

    override fun getAccessibilityNodeProvider(): AccessibilityNodeProvider? =
        if (buttons.isEmpty()) null else provider

    private val provider = object : AccessibilityNodeProvider() {
        override fun createAccessibilityNodeInfo(id: Int): AccessibilityNodeInfo? {
            if (buttons.isEmpty()) return null
            val host = this@SearchAccessibilityView
            if (id == HOST_VIEW_ID) {
                val root = AccessibilityNodeInfo.obtain(host)
                host.onInitializeAccessibilityNodeInfo(root)
                buttons.forEach { root.addChild(host, it.id) }
                return root
            }
            val index = buttons.indexOfFirst { it.id == id }
            if (index < 0) return null
            val button = buttons[index]
            val rect = Rect(
                (button.left * width).roundToInt(), (button.top * height).roundToInt(),
                (button.right * width).roundToInt(), (button.bottom * height).roundToInt(),
            )
            val origin = IntArray(2)
            getLocationOnScreen(origin)
            return AccessibilityNodeInfo.obtain(host, id).apply {
                setParent(host)
                packageName = context.packageName
                className = Button::class.java.name
                contentDescription = button.label
                text = button.value
                setBoundsInParent(rect)
                rect.offset(origin[0], origin[1])
                setBoundsInScreen(rect)
                if (index > 0) setTraversalAfter(host, buttons[index - 1].id)
                isVisibleToUser = host.isShown && !rect.isEmpty
                isEnabled = true
                isClickable = true
                isFocusable = true
                isFocused = button.focused
                isAccessibilityFocused = readerFocus == id
                addAction(AccessibilityNodeInfo.ACTION_CLICK)
                if (!isFocused) addAction(AccessibilityNodeInfo.ACTION_FOCUS)
                addAction(if (isAccessibilityFocused) AccessibilityNodeInfo.ACTION_CLEAR_ACCESSIBILITY_FOCUS
                          else AccessibilityNodeInfo.ACTION_ACCESSIBILITY_FOCUS)
            }
        }

        override fun findFocus(focus: Int): AccessibilityNodeInfo? {
            val id = when (focus) {
                AccessibilityNodeInfo.FOCUS_INPUT -> buttons.find { it.focused }?.id
                AccessibilityNodeInfo.FOCUS_ACCESSIBILITY -> readerFocus
                else -> null
            }
            return id?.let { createAccessibilityNodeInfo(it) }
        }

        override fun performAction(id: Int, action: Int, arguments: Bundle?): Boolean {
            if (!active || !isShown || buttons.none { it.id == id }) return false
            when (action) {
                AccessibilityNodeInfo.ACTION_ACCESSIBILITY_FOCUS -> {
                    if (readerFocus == id || !dispatch(id, false)) return false
                    changeReaderFocus(id)
                }
                AccessibilityNodeInfo.ACTION_CLEAR_ACCESSIBILITY_FOCUS -> {
                    if (readerFocus != id) return false
                    changeReaderFocus(null)
                }
                AccessibilityNodeInfo.ACTION_FOCUS -> return dispatch(id, false)
                AccessibilityNodeInfo.ACTION_CLICK -> {
                    if (!dispatch(id, true)) return false
                    announce(id, AccessibilityEvent.TYPE_VIEW_CLICKED)
                }
                else -> return false
            }
            return true
        }
    }
}
