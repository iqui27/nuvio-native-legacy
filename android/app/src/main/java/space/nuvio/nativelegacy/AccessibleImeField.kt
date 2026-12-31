package space.nuvio.nativelegacy

import android.content.Context
import android.graphics.Canvas
import android.view.ViewOutlineProvider
import android.view.accessibility.AccessibilityManager
import android.widget.EditText

// TV uses the system editor as a mirror of the field drawn by SDL. Alpha zero
// also hides its native EditText node from accessibility services. Suppress
// painting instead while a service is active, preserving Android's password
// handling, selection, focus and editing actions without duplicating the text.
internal open class AccessibleImeField(context: Context) : EditText(context) {
    private val manager = context.getSystemService(Context.ACCESSIBILITY_SERVICE) as AccessibilityManager
    private val listener = AccessibilityManager.AccessibilityStateChangeListener { updateExposure() }
    private var mobile = false

    fun setMobileMode(enabled: Boolean) {
        mobile = enabled
        outlineProvider = if (mobile) ViewOutlineProvider.BACKGROUND else null
        updateExposure()
        invalidate()
    }

    private var accessibilityLabel: CharSequence? = null

    // EditText uses hint, not contentDescription, as its accessible label.
    // Keep the description only while the field is empty so API 24/25 dumps and
    // services still expose the label without hiding text typed by the user.
    fun setAccessibilityLabel(label: CharSequence?) {
        accessibilityLabel = label?.takeIf { it.isNotBlank() }
        hint = accessibilityLabel
        updateAccessibilityLabel()
    }

    override fun onTextChanged(text: CharSequence?, start: Int, before: Int, count: Int) {
        super.onTextChanged(text, start, before, count)
        updateAccessibilityLabel()
    }

    private fun updateAccessibilityLabel() {
        contentDescription = if (text.isNullOrEmpty()) accessibilityLabel else null
    }

    private fun updateExposure() {
        val expose = mobile || manager.isEnabled
        alpha = if (expose) 1f else 0f
        importantForAccessibility = when {
            mobile -> IMPORTANT_FOR_ACCESSIBILITY_AUTO
            expose -> IMPORTANT_FOR_ACCESSIBILITY_YES
            else -> IMPORTANT_FOR_ACCESSIBILITY_NO
        }
    }

    override fun onAttachedToWindow() {
        super.onAttachedToWindow()
        manager.addAccessibilityStateChangeListener(listener)
        updateExposure()
    }

    override fun onDetachedFromWindow() {
        manager.removeAccessibilityStateChangeListener(listener)
        super.onDetachedFromWindow()
    }

    override fun draw(canvas: Canvas) {
        if (mobile) super.draw(canvas)
    }
}
