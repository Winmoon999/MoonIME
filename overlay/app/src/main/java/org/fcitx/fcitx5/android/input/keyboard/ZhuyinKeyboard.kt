/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * SPDX-FileCopyrightText: Copyright 2026 Winmoon
 *
 * Zhuyin (bopomofo) keyboard layout for the Chewing plugin.
 */
package org.fcitx.fcitx5.android.input.keyboard

import android.annotation.SuppressLint
import android.content.Context
import org.fcitx.fcitx5.android.R
import org.fcitx.fcitx5.android.core.InputMethodEntry
import org.fcitx.fcitx5.android.data.theme.Theme
import org.fcitx.fcitx5.android.input.keyboard.KeyDef.Appearance.Variant
import splitties.views.imageResource

/**
 * A zhuyin key.
 *
 * - press: sends [qwerty] to the engine (standard zhuyin key mapping), so Chewing works as usual
 * - swipe down: commits [down] directly as text (never goes through the engine)
 * - swipe up: commits [up] directly as text (no swipe-up if empty)
 * - long press: ZenUI-style bar. Letter keys: [down] [up] [zhuyin] (e.g. f F ㄑ);
 *   others (digits, punctuation): [down] [zhuyin]. Slide to a cell and release to pick it;
 *   releasing without sliding picks the first cell. Zhuyin goes through the engine.
 */
class ZhuyinKey(
    zhuyin: String,
    qwerty: String,
    hint: String,
    down: String,
    up: String = "",
    percentWidth: Float = 0.1f
) : KeyDef(
    Appearance.AltText(
        displayText = zhuyin,
        altText = hint,
        textSize = 23f,
        percentWidth = percentWidth
    ),
    buildSet<KeyDef.Behavior> {
        add(KeyDef.Behavior.Press(KeyAction.FcitxKeyAction(qwerty)))
        add(KeyDef.Behavior.Swipe(KeyAction.CommitAction(down), SwipeSymbolDirection.Down))
        if (up.isNotEmpty()) {
            add(KeyDef.Behavior.Swipe(KeyAction.CommitAction(up), SwipeSymbolDirection.Up))
        }
    },
    arrayOf(
        Popup.AltPreview(zhuyin, down, up.ifEmpty { null }, true),
        zhuyinLongPressBar(zhuyin, qwerty, down, up)
    )
)

private fun zhuyinLongPressBar(
    zhuyin: String,
    qwerty: String,
    down: String,
    up: String
): KeyDef.Popup.Keyboard.Explicit {
    val zhuyinAction = KeyAction.FcitxKeyAction(qwerty)
    return if (up.isNotEmpty() && up != down) {
        KeyDef.Popup.Keyboard.Explicit(
            arrayOf(down, up, zhuyin),
            actions = arrayOf(
                KeyAction.CommitAction(down),
                KeyAction.CommitAction(up),
                zhuyinAction
            ),
            ordered = true
        )
    } else {
        KeyDef.Popup.Keyboard.Explicit(
            arrayOf(down, zhuyin),
            actions = arrayOf(KeyAction.CommitAction(down), zhuyinAction),
            ordered = true
        )
    }
}

/** A key that commits [commit] directly as text (first candidate is committed first). */
class CommitKey(
    text: String,
    commit: String = text,
    percentWidth: Float = 0.1f,
    variant: Variant = Variant.Alternative,
    popup: Array<KeyDef.Popup>? = null
) : KeyDef(
    Appearance.Text(
        displayText = text,
        textSize = 23f,
        percentWidth = percentWidth,
        variant = variant
    ),
    setOf(
        Behavior.Press(KeyAction.CommitAction(commit))
    ),
    popup ?: arrayOf(
        Popup.Preview(text)
    )
)

// Long-press menu of the full-width period key. Two rows of 5, all committed as text.
// Items are listed in the order the popup assigns them: item 0 sits under the finger (centre
// column), then right, left, ... so the on-screen order is [4, 2, 0, 1, 3].
// Top row    : -  _  .  (  )
// Bottom row : 、  :  ...  !  ?
private val PeriodMenu = KeyDef.Popup.Keyboard.Explicit(
    arrayOf(
        // bottom row (indices 0..4)
        "...", "!", ":", "?", "\u3001",
        // top row (indices 5..9)
        ".", "(", "_", ")", "-"
    ),
    commit = true
)

@SuppressLint("ViewConstructor")
class ZhuyinKeyboard(
    context: Context,
    theme: Theme
) : BaseKeyboard(context, theme, Layout) {

    companion object {
        const val Name = "Zhuyin"

        // first row has 11 keys, the other rows have 10
        private const val W1 = 1f / 11f

        private fun lower(zhuyin: String, key: String) =
            ZhuyinKey(zhuyin, key, key, key, key.uppercase())

        val Layout: List<List<KeyDef>> = listOf(
            listOf(
                ZhuyinKey("\u3105", "1", "1", "1", percentWidth = W1),
                ZhuyinKey("\u3109", "2", "2", "2", percentWidth = W1),
                ZhuyinKey("\u02c7", "3", "3", "3", percentWidth = W1),
                ZhuyinKey("\u02cb", "4", "4", "4", percentWidth = W1),
                ZhuyinKey("\u3113", "5", "5", "5", percentWidth = W1),
                ZhuyinKey("\u02ca", "6", "6", "6", percentWidth = W1),
                ZhuyinKey("\u02d9", "7", "7", "7", percentWidth = W1),
                ZhuyinKey("\u311a", "8", "8", "8", percentWidth = W1),
                ZhuyinKey("\u311e", "9", "9", "9", percentWidth = W1),
                ZhuyinKey("\u3122", "0", "0", "0", percentWidth = W1),
                ZhuyinKey("\u3126", "-", "*", "*", percentWidth = W1)
            ),
            listOf(
                lower("\u3106", "q"),
                lower("\u310a", "w"),
                lower("\u310d", "e"),
                lower("\u3110", "r"),
                lower("\u3114", "t"),
                lower("\u3117", "y"),
                lower("\u3127", "u"),
                lower("\u311b", "i"),
                lower("\u311f", "o"),
                lower("\u3123", "p")
            ),
            listOf(
                lower("\u3107", "a"),
                lower("\u310b", "s"),
                lower("\u310e", "d"),
                lower("\u3111", "f"),
                lower("\u3115", "g"),
                lower("\u3118", "h"),
                lower("\u3128", "j"),
                lower("\u311c", "k"),
                lower("\u3120", "l"),
                ZhuyinKey("\u3124", ";", ":", ":")
            ),
            listOf(
                lower("\u3108", "z"),
                lower("\u310c", "x"),
                lower("\u310f", "c"),
                lower("\u3112", "v"),
                lower("\u3116", "b"),
                lower("\u3119", "n"),
                lower("\u3129", "m"),
                ZhuyinKey("\u311d", ",", ",", ","),
                ZhuyinKey("\u3121", ".", ".", "."),
                ZhuyinKey("\u3125", "/", "?", "?")
            ),
            listOf(
                LanguageKey(),
                LayoutSwitchKey("1@#", SymbolKeyboard.Name1, 0.1f),
                CommitKey("\uff0c"),
                SpaceKey(),
                CommitKey(
                    "\u3002",
                    popup = arrayOf(KeyDef.Popup.Preview("\u3002"), PeriodMenu)
                ),
                BackspaceKey(),
                ReturnKey()
            )
        )
    }

    val lang: TextKeyView by lazy { findViewById(R.id.button_lang) }
    val space: TextKeyView by lazy { findViewById(R.id.button_space) }
    val `return`: ImageKeyView by lazy { findViewById(R.id.button_return) }

    override fun onReturnDrawableUpdate(returnDrawable: Int) {
        `return`.img.imageResource = returnDrawable
    }

    override fun onInputMethodUpdate(ime: InputMethodEntry) {
        lang.mainText.text = languageLabel(ime)
        space.mainText.text = buildString {
            append(ime.displayName)
            ime.subMode.run { label.ifEmpty { name.ifEmpty { null } } }?.let { append(" ($it)") }
        }
    }
}
