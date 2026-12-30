package space.nuvio.nativelegacy

import android.app.Activity
import android.content.Context
import android.graphics.Rect
import android.os.Looper
import android.view.View
import android.view.ViewGroup
import android.view.accessibility.AccessibilityManager
import android.view.accessibility.AccessibilityNodeInfo.*
import android.view.accessibility.AccessibilityNodeProvider.HOST_VIEW_ID
import org.junit.Assert.*
import org.junit.Test
import org.junit.runner.RunWith
import org.robolectric.Robolectric
import org.robolectric.RobolectricTestRunner
import org.robolectric.Shadows.shadowOf
import org.robolectric.annotation.Config

@RunWith(RobolectricTestRunner::class)
@Config(sdk = [24, 34])
class SearchAccessibilityViewTest {
    private val activity = Robolectric.buildActivity(Activity::class.java).setup().get()
    private val manager = shadowOf(activity.getSystemService(Context.ACCESSIBILITY_SERVICE) as AccessibilityManager)
    private val subscriptions = mutableListOf<Boolean>()
    private val actions = mutableListOf<Pair<Int, Boolean>>()
    private var accept = true
    private val bar = SearchAccessibilityView(activity, { subscriptions.add(it) }) { id, activate ->
        actions.add(id to activate)
        accept
    }
    private val field = SearchButton(1, "بحث", "بحث 2026", true, .1f, .2f, .7f, .4f)
    private val phone = SearchButton(3, "Celular", null, false, .8f, .2f, .9f, .4f)
    private val buttons = listOf(field, phone)

    private fun attach(enabled: Boolean = true) {
        manager.setEnabled(enabled)
        activity.setContentView(bar)
        shadowOf(Looper.getMainLooper()).idle()
        bar.layout(20, 10, 1020, 510)
        bar.publish(buttons)
    }

    @Test fun serviceAndWindowGateSubscriptionAndInvalidateOldNodes() {
        attach(false)
        assertTrue(subscriptions.isEmpty())
        assertNull(bar.accessibilityNodeProvider)
        manager.setEnabled(true)
        bar.publish(buttons)
        val provider = bar.accessibilityNodeProvider!!
        manager.setEnabled(false)
        bar.publish(buttons)
        assertNull(bar.accessibilityNodeProvider)
        assertNull(provider.createAccessibilityNodeInfo(1))
        assertFalse(provider.performAction(1, ACTION_CLICK, null))
        manager.setEnabled(true)
        assertNull(bar.accessibilityNodeProvider)
        bar.publish(buttons)
        (bar.parent as ViewGroup).removeView(bar)
        manager.setEnabled(false)
        manager.setEnabled(true)
        assertNull(bar.accessibilityNodeProvider)
        assertEquals(listOf(true, false, true, false), subscriptions)
        assertTrue(actions.isEmpty())
    }

    @Test fun rtlUsesViewportAndStableIdsWhenVoiceIsAbsent() {
        attach()
        bar.layoutDirection = View.LAYOUT_DIRECTION_RTL
        val provider = bar.accessibilityNodeProvider!!
        assertEquals(2, provider.createAccessibilityNodeInfo(HOST_VIEW_ID)!!.childCount)
        assertNull(provider.createAccessibilityNodeInfo(2))
        val input = provider.findFocus(FOCUS_INPUT)!!
        assertEquals("بحث 2026", input.text)
        assertEquals("بحث", input.contentDescription)
        assertEquals("android.widget.Button", input.className)
        assertTrue(input.isClickable && input.isFocused && input.isEnabled)
        val rect = Rect()
        input.getBoundsInParent(rect)
        assertEquals(Rect(100, 100, 700, 200), rect)
        val origin = IntArray(2)
        bar.getLocationOnScreen(origin)
        provider.createAccessibilityNodeInfo(3)!!.getBoundsInScreen(rect)
        rect.offset(-origin[0], -origin[1])
        assertEquals(Rect(800, 100, 900, 200), rect)
    }

    @Test fun focusAndClickAreSeparateAndStaleIdsCannotActivate() {
        attach()
        val provider = bar.accessibilityNodeProvider!!
        assertTrue(provider.performAction(3, ACTION_ACCESSIBILITY_FOCUS, null))
        assertEquals("Celular", provider.findFocus(FOCUS_ACCESSIBILITY)!!.contentDescription)
        assertTrue(provider.performAction(3, ACTION_CLICK, null))
        bar.publish(listOf(field.copy(focused = false), phone.copy(focused = true)))
        bar.publish(buttons)
        assertEquals("بحث", provider.findFocus(FOCUS_ACCESSIBILITY)!!.contentDescription)
        assertTrue(provider.performAction(1, ACTION_CLEAR_ACCESSIBILITY_FOCUS, null))
        assertNull(provider.findFocus(FOCUS_ACCESSIBILITY))
        accept = false
        assertFalse(provider.performAction(3, ACTION_ACCESSIBILITY_FOCUS, null))
        assertNull(provider.findFocus(FOCUS_ACCESSIBILITY))
        bar.publish(listOf(field))
        assertFalse(provider.performAction(3, ACTION_CLICK, null))
        bar.publish(emptyList())
        assertNull(bar.accessibilityNodeProvider)
        assertEquals(listOf(3 to false, 3 to true, 3 to false), actions)
    }
}
