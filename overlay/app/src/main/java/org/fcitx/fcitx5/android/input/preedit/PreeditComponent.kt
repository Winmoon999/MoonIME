/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * SPDX-FileCopyrightText: Copyright 2021-2023 Fcitx5 for Android Contributors
 * SPDX-FileCopyrightText: Copyright 2026 Winmoon (modifications)
 * Modified by Winmoon in 2026; see NOTICE.md for a summary of the changes.
 */
package org.fcitx.fcitx5.android.input.preedit

import android.annotation.SuppressLint
import android.text.TextUtils
import android.view.MotionEvent
import android.view.View
import android.widget.TextView
import org.fcitx.fcitx5.android.core.FcitxEvent
import org.fcitx.fcitx5.android.core.FormattedText
import org.fcitx.fcitx5.android.core.InputMethodEntry
import org.fcitx.fcitx5.android.core.KeyStates
import org.fcitx.fcitx5.android.core.KeySym
import org.fcitx.fcitx5.android.data.theme.Theme
import org.fcitx.fcitx5.android.data.theme.ThemeManager
import org.fcitx.fcitx5.android.input.broadcast.InputBroadcastReceiver
import org.fcitx.fcitx5.android.input.dependency.context
import org.fcitx.fcitx5.android.input.dependency.inputMethodService
import org.fcitx.fcitx5.android.input.dependency.theme
import org.mechdancer.dependency.Dependent
import org.mechdancer.dependency.UniqueComponent
import org.mechdancer.dependency.manager.ManagedHandler
import org.mechdancer.dependency.manager.managedHandler
import splitties.dimensions.dp
import splitties.views.backgroundColor
import splitties.views.horizontalPadding

/**
 * Tappable composing text (Chewing only): tap a character to move the cursor there,
 * the candidate list then shows the candidates of that character.
 */
@SuppressLint("ViewConstructor")
class ComposingStripView(
    ctx: android.content.Context,
    private val onTapIndex: (Int) -> Unit
) : TextView(ctx) {
    init {
        maxLines = 3
        ellipsize = TextUtils.TruncateAt.END
        textSize = 20f
        isClickable = true
    }

    @SuppressLint("ClickableViewAccessibility")
    override fun onTouchEvent(event: MotionEvent): Boolean {
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN -> return true
            MotionEvent.ACTION_UP -> {
                val l = layout ?: return true
                val x = event.x - totalPaddingLeft + scrollX
                val y = event.y - totalPaddingTop + scrollY
                val line = l.getLineForVertical(y.toInt().coerceAtLeast(0))
                var off = l.getOffsetForHorizontal(line, x)
                // getOffsetForHorizontal gives the nearest boundary, we need the character under the finger
                if (x < l.getPrimaryHorizontal(off) && off > 0) off -= 1
                if (text.isNotEmpty()) {
                    onTapIndex(off.coerceIn(0, text.length - 1))
                }
                return true
            }
        }
        return true
    }
}

class PreeditComponent : UniqueComponent<PreeditComponent>(), Dependent, InputBroadcastReceiver,
    ManagedHandler by managedHandler() {

    private val context by manager.context()
    private val theme by manager.theme()
    private val service by manager.inputMethodService()

    private var isChewing = false

    val ui by lazy {
        val keyBorder = ThemeManager.prefs.keyBorder.getValue()
        val bkgColor =
            if (!keyBorder && theme is Theme.Builtin) theme.barColor else theme.backgroundColor
        PreeditUi(context, theme, setupTextView = {
            backgroundColor = bkgColor
            horizontalPadding = dp(8)
        }).apply {
            // TODO make it customizable
            root.alpha = 0.8f
            root.visibility = View.INVISIBLE
        }
    }

    val strip by lazy {
        val keyBorder = ThemeManager.prefs.keyBorder.getValue()
        val bkgColor =
            if (!keyBorder && theme is Theme.Builtin) theme.barColor else theme.backgroundColor
        ComposingStripView(context) { index ->
            // KeySym 0x100E001 + n: private-use "move cursor to character n" key, handled by the chewing engine
            service.postFcitxJob {
                sendKey(KeySym(0x100E001 + index), KeyStates.Virtual)
            }
        }.apply {
            setTextColor(theme.keyTextColor)
            backgroundColor = bkgColor
            horizontalPadding = dp(8)
            setPadding(paddingLeft, dp(4), paddingRight, dp(4))
            visibility = View.GONE
        }
    }

    private fun updateStrip(data: FormattedText) {
        if (isChewing && !data.isEmpty()) {
            strip.text = data.toSpannedString(theme.genericActiveBackgroundColor)
            strip.visibility = View.VISIBLE
        } else {
            strip.text = ""
            strip.visibility = View.GONE
        }
    }


    override fun onImeUpdate(ime: InputMethodEntry) {
        isChewing = ime.uniqueName == "chewing"
        if (!isChewing) {
            strip.text = ""
            strip.visibility = View.GONE
        }
    }

    override fun onInputPanelUpdate(data: FcitxEvent.InputPanelEvent.Data) {
        if (isChewing) {
            // Chewing: composing text lives only in the clickable strip above the keyboard
            updateStrip(data.preedit)
            ui.root.visibility = View.INVISIBLE
            return
        }
        ui.update(data)
        ui.root.visibility = if (ui.visible) View.VISIBLE else View.INVISIBLE
    }
}
