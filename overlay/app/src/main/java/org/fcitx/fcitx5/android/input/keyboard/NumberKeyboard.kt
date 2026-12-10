/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * SPDX-FileCopyrightText: Copyright 2021-2023 Fcitx5 for Android Contributors
 * SPDX-FileCopyrightText: Copyright 2026 Winmoon (modifications)
 * Modified by Winmoon in 2026; see NOTICE.md for a summary of the changes.
 */
package org.fcitx.fcitx5.android.input.keyboard

import android.annotation.SuppressLint
import android.content.Context
import org.fcitx.fcitx5.android.R
import org.fcitx.fcitx5.android.data.theme.Theme
import org.fcitx.fcitx5.android.input.keyboard.KeyDef.Appearance.Variant
import org.fcitx.fcitx5.android.input.popup.PopupAction
import splitties.views.imageResource

/**
 * A key of the number panel. Press commits [text] directly as text (never goes through the
 * input method engine); swipe down commits [hint] (shown as small text on the key).
 */
class NumKey(
    text: String,
    hint: String = "",
    textSize: Float = 30f,
    variant: Variant = Variant.Normal,
    percentWidth: Float = 0.2f
) : KeyDef(
    if (hint.isEmpty()) {
        Appearance.Text(text, textSize, percentWidth = percentWidth, variant = variant)
    } else {
        Appearance.AltText(text, hint, textSize, percentWidth = percentWidth, variant = variant)
    },
    buildSet<KeyDef.Behavior> {
        add(KeyDef.Behavior.Press(KeyAction.CommitAction(text)))
        if (hint.isNotEmpty()) {
            add(KeyDef.Behavior.Swipe(KeyAction.CommitAction(hint), SwipeSymbolDirection.Down))
        }
    },
    null
)

@SuppressLint("ViewConstructor")
class NumberKeyboard(
    context: Context,
    theme: Theme,
) : BaseKeyboard(context, theme, Layout) {

    companion object {
        const val Name = "Number"

        private val Alt = Variant.Alternative

        // ZenUI-style number pad (toolbar "123"): symbol column + 3x3 pad + symbol column.
        // Leave it by pressing "123" in the toolbar again.
        val Layout: List<List<KeyDef>> = listOf(
            listOf(
                NumKey("+", textSize = 23f, variant = Alt),
                NumKey("1"),
                NumKey("2"),
                NumKey("3"),
                NumKey(",", textSize = 23f, variant = Alt)
            ),
            listOf(
                NumKey("(", textSize = 23f, variant = Alt),
                NumKey("4"),
                NumKey("5"),
                NumKey("6"),
                NumKey(";", ":", textSize = 23f, variant = Alt)
            ),
            listOf(
                NumKey(")", "_", textSize = 23f, variant = Alt),
                NumKey("7"),
                NumKey("8"),
                NumKey("9"),
                BackspaceKey(0.2f)
            ),
            listOf(
                NumKey(".", "/", textSize = 23f, variant = Alt),
                NumKey("*", textSize = 23f, variant = Alt),
                NumKey("0"),
                NumKey("#", textSize = 23f, variant = Alt),
                ReturnKey(0.2f)
            )
        )
    }

    val backspace: ImageKeyView by lazy { findViewById(R.id.button_backspace) }
    val `return`: ImageKeyView by lazy { findViewById(R.id.button_return) }

    override fun onReturnDrawableUpdate(returnDrawable: Int) {
        `return`.img.imageResource = returnDrawable
    }

    @SuppressLint("MissingSuperCall")
    override fun onPopupAction(action: PopupAction) {
        // leave empty on purpose to disable popup in NumberKeyboard
    }

}
