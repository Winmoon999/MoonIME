/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * SPDX-FileCopyrightText: Copyright 2021-2023 Fcitx5 for Android Contributors
 * SPDX-FileCopyrightText: Copyright 2026 Winmoon (modifications)
 * Modified by Winmoon in 2026; see NOTICE.md for a summary of the changes.
 */
package org.fcitx.fcitx5.android.input.popup

import android.content.Context
import android.graphics.Color
import android.graphics.Rect
import android.graphics.drawable.Drawable
import android.graphics.drawable.GradientDrawable
import android.graphics.drawable.InsetDrawable
import android.view.ViewOutlineProvider
import androidx.core.graphics.ColorUtils
import org.fcitx.fcitx5.android.data.theme.Theme
import org.fcitx.fcitx5.android.input.AutoScaleTextView
import org.fcitx.fcitx5.android.input.keyboard.KeyAction
import splitties.dimensions.dp
import splitties.views.dsl.core.Ui
import splitties.views.dsl.core.add
import splitties.views.dsl.core.frameLayout
import splitties.views.dsl.core.horizontalLayout
import splitties.views.dsl.core.lParams
import splitties.views.dsl.core.matchParent
import splitties.views.dsl.core.verticalLayout
import splitties.views.dsl.core.view
import splitties.views.gravityCenter
import splitties.views.gravityEnd
import splitties.views.gravityStart
import kotlin.math.ceil
import kotlin.math.floor
import kotlin.math.roundToInt

/**
 * @param ctx [Context]
 * @param theme [Theme]
 * @param outerBounds bound [Rect] of [PopupComponent] root view.
 * @param triggerBounds bound [Rect] of popup trigger view. Used to calculate free space of both sides and
 * determine column order. See [focusColumn] and [columnOrder].
 * @param onDismissSelf callback when popup keyboard wants to close
 * @param radius popup keyboard and key radius
 * @param keyWidth key width in popup keyboard
 * @param keyHeight key height in popup keyboard
 * @param popupHeight popup preview view height. Used to transform gesture coordinate from
 * trigger view to popup keyboard view. See [offsetX] and [offsetY].
 * @param keys character to commit when triggered
 * @param labels symbols to show on keys
 * @param actions optional per-key actions (overrides [commit])
 * @param ordered fixed left-to-right order with the first key under the finger
 */
class PopupKeyboardUi(
    override val ctx: Context,
    theme: Theme,
    outerBounds: Rect,
    triggerBounds: Rect,
    onDismissSelf: PopupContainerUi.() -> Unit = {},
    private val radius: Float,
    private val keyWidth: Int,
    private val keyHeight: Int,
    private val popupHeight: Int,
    private val keys: Array<String>,
    private val labels: Array<String>,
    private val commit: Boolean = false,
    // per-item actions (overrides [commit]); see KeyDef.Popup.Keyboard.Explicit
    private val actions: Array<KeyAction>? = null,
    // one fixed row, item 0 under the finger; mirrored near the right screen edge
    private val ordered: Boolean = false
) : PopupContainerUi(ctx, theme, outerBounds, triggerBounds, onDismissSelf) {

    class PopupKeyUi(override val ctx: Context, val theme: Theme, val text: String) : Ui {

        val textView = view(::AutoScaleTextView) {
            text = this@PopupKeyUi.text
            scaleMode = AutoScaleTextView.Mode.Proportional
            textSize = 23f
            setTextColor(theme.keyTextColor)
        }

        override val root = frameLayout {
            add(textView, lParams {
                gravity = gravityCenter
            })
        }
    }

    private val inactiveBackground = GradientDrawable().apply {
        cornerRadius = radius
        setColor(theme.popupBackgroundColor)
    }

    // ordered (ZenUI-style) bar: every cell looks like a separate key, drawn inside a slightly
    // larger rounded frame. [pad] is the frame padding, [gap] the visual gap between cells.
    private val pad = if (ordered) ctx.dp(5) else 0
    private val gap = ctx.dp(2)

    private fun cellBackground(color: Int) = InsetDrawable(
        GradientDrawable().apply {
            cornerRadius = radius
            setColor(color)
        },
        gap
    )

    private val focusBackground: Drawable = if (ordered) {
        cellBackground(theme.genericActiveBackgroundColor)
    } else {
        GradientDrawable().apply {
            cornerRadius = radius
            setColor(theme.genericActiveBackgroundColor)
        }
    }

    // cells must stand out from the frame: lighten a dark frame, darken a light one
    private val cellInactiveBackground: Drawable? = if (ordered) {
        val frame = theme.popupBackgroundColor
        val cell = if (ColorUtils.calculateLuminance(frame) < 0.5) {
            ColorUtils.blendARGB(frame, Color.WHITE, 0.22f)
        } else {
            ColorUtils.blendARGB(frame, Color.BLACK, 0.12f)
        }
        cellBackground(cell)
    } else null

    private val rowCount: Int
    private val columnCount: Int

    // ordered mode only: the bar does not fit to the right of the finger, so it is mirrored
    private val mirrored: Boolean

    // those 2 variables meas initial focus row/column during initialization
    private val focusRow: Int
    private val focusColumn: Int

    init {
        val keyCount: Float = keys.size.toFloat()
        if (ordered) {
            rowCount = 1
            columnCount = keys.size
            val barRight = triggerBounds.left + (triggerBounds.width() - keyWidth) / 2 +
                    keyWidth * columnCount
            mirrored = barRight > outerBounds.right
            focusRow = 0
            focusColumn = if (mirrored) columnCount - 1 else 0
        } else {
            rowCount = ceil(keyCount / 5).toInt()
            columnCount = (keyCount / rowCount).roundToInt()
            mirrored = false
            focusRow = 0
            focusColumn = calcInitialFocusedColumn(columnCount, keyWidth, outerBounds, triggerBounds)
        }
    }

    /**
     * Offset on X axis made up of 2 parts:
     *  1. from trigger view bounds left to popup entry view left
     *  2. from left-most column to initial focused column
     *
     * Offset on Y axis made up of 2 parts as well:
     *  1. from trigger view top to popup entry view top
     *  2. from top-most row to initial focused row (bottom row)
     *
     * ```
     *                    c───┬───┬───┐
     *                    │   │ 4 │ 5 │
     *                 ┌─ ├───p───┼───┤ ─┐
     *   popupKeyHeight│  │ 3 │ 1 │ 2 │  │
     *                 └─ └───┼───┼───┘  │
     *                        │   │      │popupHeight
     *                 ┌───── │o─┐│      │
     *  bounds.height()│      ││a││      │
     *                 └───── └┴─┴┘ ─────┘
     * ```
     * o: trigger view top-left origin
     *
     * p: popup preview ([PopupEntryUi]) top-left origin
     *
     * c: container view top-left origin
     *
     * Applying only `1.` parts of both X and Y offset, the origin should transform from `o` to `p`.
     * `2.` parts of both offset transform it from `p` to `c`.
     */
    // minus [pad]: cells keep their position, the frame grows around them
    override val offsetX =
        ((triggerBounds.width() - keyWidth) / 2) - (keyWidth * focusColumn) - pad
    override val offsetY =
        (triggerBounds.height() - popupHeight) - (keyHeight * (rowCount - 1)) - pad

    private val columnOrder = if (ordered) {
        IntArray(columnCount) { if (mirrored) columnCount - 1 - it else it }
    } else {
        createColumnOrder(columnCount, focusColumn)
    }

    /**
     * row with smaller index displays at bottom.
     * for example, keyOrders array:
     * ```
     * [[2, 0, 1, 3], [6, 4, 5, 7]]
     * ```
     * displays as
     * ```
     * | 6 | 4 | 5 | 7 |
     * | 2 | 0 | 1 | 3 |
     * ```
     * in which `0` indicates default focus
     */
    private val keyOrders = Array(rowCount) { row ->
        IntArray(columnCount) { col -> row * columnCount + columnOrder[col] }
    }

    private var focusedIndex = keyOrders[focusRow][focusColumn]

    private val keyUis = labels.map {
        PopupKeyUi(ctx, theme, it)
    }

    init {
        keyUis.forEach { it.root.background = cellInactiveBackground }
        markFocus(focusedIndex)
    }

    override val root = verticalLayout root@{
        background = inactiveBackground
        setPadding(pad, pad, pad, pad)
        outlineProvider = ViewOutlineProvider.BACKGROUND
        elevation = dp(2f)
        // add rows in reverse order, because newly added view shows at bottom
        for (i in rowCount - 1 downTo 0) {
            val order = keyOrders[i]
            add(horizontalLayout row@{
                for (j in 0 until columnCount) {
                    val keyUi = keyUis.getOrNull(order[j])
                    if (keyUi == null) {
                        // align columns to right (end) when first column is empty, eg.
                        // |   | 6 | 5 | 4 |(no free space)
                        // | 3 | 2 | 1 | 0 |(no free space)
                        gravity = if (j == 0) gravityEnd else gravityStart
                    } else {
                        add(keyUi.root, lParams(keyWidth, keyHeight))
                    }
                }
            }, lParams(width = matchParent))
        }
    }

    private fun markFocus(index: Int) {
        keyUis.getOrNull(index)?.apply {
            root.background = focusBackground
            textView.setTextColor(theme.genericActiveForegroundColor)
        }
    }

    private fun markInactive(index: Int) {
        keyUis.getOrNull(index)?.apply {
            root.background = cellInactiveBackground
            textView.setTextColor(if (ordered) theme.keyTextColor else theme.popupTextColor)
        }
    }

    override fun onChangeFocus(rawX: Float, rawY: Float): Boolean {
        val x = rawX - pad
        val y = rawY - pad
        // move to next row when gesture moves above 30% from bottom of current row
        var newRow = rowCount - (y / keyHeight - 0.2).roundToInt()
        // move to next column when gesture moves out of current column
        var newColumn = floor(x / keyWidth).toInt()
        // retain focus when gesture moves between ±2 rows/columns of range
        if (newRow < -2 || newRow > rowCount + 1 || newColumn < -2 || newColumn > columnCount + 1) {
            onDismissSelf(this)
            return true
        }
        newRow = limitIndex(newRow, rowCount)
        newColumn = limitIndex(newColumn, columnCount)
        val newFocus = keyOrders[newRow][newColumn]
        if (newFocus < keyUis.size) {
            markInactive(focusedIndex)
            markFocus(newFocus)
            focusedIndex = newFocus
        }
        return false
    }

    override fun onTrigger(): KeyAction? {
        actions?.let { return it.getOrNull(focusedIndex) }
        val key = keys.getOrNull(focusedIndex) ?: return null
        return if (commit) KeyAction.CommitAction(key) else KeyAction.FcitxKeyAction(key)
    }

}
