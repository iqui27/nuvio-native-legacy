package space.nuvio.nativelegacy

import android.app.Activity
import android.content.Context
import android.graphics.Canvas
import android.os.Bundle
import android.os.Looper
import android.text.InputType
import android.view.View
import android.view.ViewGroup
import android.view.accessibility.AccessibilityManager
import android.view.accessibility.AccessibilityNodeInfo
import android.widget.EditText
import android.widget.FrameLayout
import org.junit.AfterClass
import org.junit.Assert.*
import org.junit.BeforeClass
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.Robolectric
import org.robolectric.RobolectricTestRunner
import org.robolectric.Shadows.shadowOf
import org.robolectric.annotation.Config

@RunWith(RobolectricTestRunner::class)
@Config(sdk = [24, 34])
class AccessibleImeFieldTest {
    companion object {
        // Robolectric 4.14 defaults to GONE windows even after Activity.setup().
        private const val WINDOW_FLAG = "robolectric.areWindowsMarkedVisible"
        private val original = System.getProperty(WINDOW_FLAG)

        @BeforeClass @JvmStatic fun showWindows() {
            System.setProperty(WINDOW_FLAG, "true")
        }

        @AfterClass @JvmStatic fun restoreWindows() {
            if (original == null) System.clearProperty(WINDOW_FLAG)
            else System.setProperty(WINDOW_FLAG, original)
        }
    }

    private val activity = Robolectric.buildActivity(Activity::class.java).setup().get()
    private val manager = shadowOf(activity.getSystemService(Context.ACCESSIBILITY_SERVICE) as AccessibilityManager)
    private val field = AccessibleImeField(activity).apply {
        setMobileMode(false)
        isFocusableInTouchMode = true
        activity.setContentView(this, FrameLayout.LayoutParams(1, 1))
        shadowOf(Looper.getMainLooper()).idle()
        requestFocus()
    }

    @Test fun tvTracksServicesOnlyWhileAttached() {
        manager.setEnabled(false)
        assertEquals(0f, field.alpha)
        assertEquals(View.IMPORTANT_FOR_ACCESSIBILITY_NO, field.importantForAccessibility)
        manager.setEnabled(true)
        assertEquals(1f, field.alpha)
        assertEquals(View.IMPORTANT_FOR_ACCESSIBILITY_YES, field.importantForAccessibility)
        assertNull(field.outlineProvider)
        (field.parent as ViewGroup).removeView(field)
        manager.setEnabled(false)
        assertEquals(1f, field.alpha)
        activity.setContentView(field)
        assertEquals(0f, field.alpha)
    }

    @Test fun tvKeepsNativeEditingAndPasswordSemantics() {
        manager.setEnabled(true)
        shadowOf(Looper.getMainLooper()).idle()
        val node = field.createAccessibilityNodeInfo()
        assertTrue(node.isVisibleToUser)
        assertEquals(EditText::class.java.name, node.className)
        assertTrue(node.isEditable)
        assertTrue(node.isFocused)
        val args = Bundle().apply {
            putCharSequence(AccessibilityNodeInfo.ACTION_ARGUMENT_SET_TEXT_CHARSEQUENCE, "abc")
        }
        assertTrue(field.performAccessibilityAction(AccessibilityNodeInfo.ACTION_SET_TEXT, args))
        assertEquals("abc", field.text.toString())
        field.inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_VARIATION_PASSWORD
        val password = field.createAccessibilityNodeInfo()
        assertTrue(password.isPassword)
        assertNull(password.contentDescription)
        field.setAccessibilityLabel("Nome do perfil")
        assertEquals("Nome do perfil", field.hint)
        assertNull(field.createAccessibilityNodeInfo().contentDescription)
        field.setText("")
        assertEquals("Nome do perfil", field.createAccessibilityNodeInfo().contentDescription)
        field.setAccessibilityLabel("")
        assertNull(field.hint)
        assertNull(field.createAccessibilityNodeInfo().contentDescription)
        field.visibility = View.GONE
        assertFalse(field.createAccessibilityNodeInfo().isVisibleToUser)
    }

    @Test fun onlyMobilePaintsTheEditor() {
        manager.setEnabled(true)
        var draws = 0
        val editor = object : AccessibleImeField(activity) {
            override fun onDraw(canvas: Canvas) { draws++ }
        }
        editor.setMobileMode(false)
        editor.draw(Canvas())
        assertEquals(0, draws)
        editor.setMobileMode(true)
        manager.setEnabled(false)
        editor.draw(Canvas())
        assertEquals(1, draws)
        assertEquals(1f, editor.alpha)
        assertEquals(View.IMPORTANT_FOR_ACCESSIBILITY_AUTO, editor.importantForAccessibility)
    }
}
