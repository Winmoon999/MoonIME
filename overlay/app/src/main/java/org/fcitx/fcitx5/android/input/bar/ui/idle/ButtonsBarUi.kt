/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * SPDX-FileCopyrightText: Copyright 2021-2023 Fcitx5 for Android Contributors
 * SPDX-FileCopyrightText: Copyright 2026 Winmoon (modifications)
 * Modified by Winmoon in 2026; see NOTICE.md for a summary of the changes.
 */
package org.fcitx.fcitx5.android.input.bar.ui.idle

import android.content.Context
import android.graphics.Typeface
import android.view.Gravity
import android.view.View
import android.widget.HorizontalScrollView
import android.widget.LinearLayout
import android.widget.TextView
import org.fcitx.fcitx5.android.R
import org.fcitx.fcitx5.android.data.theme.Theme
import org.fcitx.fcitx5.android.input.bar.ui.ToolButton
import org.fcitx.fcitx5.android.utils.borderlessRippleDrawable
import org.fcitx.fcitx5.android.utils.circlePressHighlightDrawable
import splitties.dimensions.dp
import splitties.views.dsl.core.Ui
import splitties.views.dsl.core.view

/**
 * ZenUI-style idle toolbar: language, emoji, 123, undo, redo, clipboard.
 * (the hide-keyboard button stays at the right end, see IdleUi)
 */
class ButtonsBarUi(override val ctx: Context, private val theme: Theme) : Ui {

    private val row = LinearLayout(ctx).apply {
        orientation = LinearLayout.HORIZONTAL
        gravity = Gravity.CENTER_VERTICAL
    }

    // swipe left / right to reach the buttons at the end
    override val root = HorizontalScrollView(ctx).apply {
        isHorizontalScrollBarEnabled = false
        overScrollMode = View.OVER_SCROLL_NEVER
        isFillViewport = false
        addView(row, android.view.ViewGroup.LayoutParams(
            android.view.ViewGroup.LayoutParams.WRAP_CONTENT,
            android.view.ViewGroup.LayoutParams.MATCH_PARENT
        ))
    }

    // about 6.5 buttons are visible at once, so the half visible one shows the bar can be scrolled
    private val cellWidth =
        ((ctx.resources.displayMetrics.widthPixels - ctx.dp(40)) / 6.5f).toInt()
            .coerceAtMost(ctx.dp(72))

    private fun cellParams() = LinearLayout.LayoutParams(cellWidth, ctx.dp(40))

    private fun textButton(label: String) = TextView(ctx).apply {
        text = label
        textSize = 16f
        typeface = Typeface.DEFAULT_BOLD
        gravity = Gravity.CENTER
        isClickable = true
        isFocusable = true
        setTextColor(theme.altKeyTextColor)
        background = if (ToolButton.disableAnimation) {
            circlePressHighlightDrawable(theme.keyPressHighlightColor)
        } else {
            borderlessRippleDrawable(theme.keyPressHighlightColor, ctx.dp(20))
        }
        row.addView(this, cellParams())
    }

    private fun toolButton(icon: Int) = ToolButton(ctx, icon, theme).also {
        row.addView(it, cellParams())
    }

    /** shows the current input method (zhuyin / En / Jp); tap = switch, long press = picker */
    val langButton = textButton("En")

    val emojiButton = toolButton(R.drawable.ic_baseline_tag_faces_24).apply {
        contentDescription = "Emoji"
    }

    /** number & symbol layout, same as the "1@#" key */
    val numberButton = textButton("123")

    val undoButton = toolButton(R.drawable.ic_baseline_undo_24).apply {
        contentDescription = ctx.getString(R.string.undo)
    }

    val redoButton = toolButton(R.drawable.ic_baseline_redo_24).apply {
        contentDescription = ctx.getString(R.string.redo)
    }

    val clipboardButton = toolButton(R.drawable.ic_clipboard).apply {
        contentDescription = ctx.getString(R.string.clipboard)
    }

    /** drag left / right / up / down on this button to move the cursor */
    val cursorMoveButton = toolButton(R.drawable.ic_cursor_move).apply {
        contentDescription = "Cursor"
    }

    /** opens the menu (status area) */
    val moreButton = toolButton(R.drawable.ic_baseline_more_horiz_24).apply {
        contentDescription = "Menu"
    }

}
