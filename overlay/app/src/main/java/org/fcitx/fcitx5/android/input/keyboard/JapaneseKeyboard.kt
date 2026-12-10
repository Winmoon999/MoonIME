/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * SPDX-FileCopyrightText: Copyright 2026 Winmoon
 *
 * Japanese (romaji) layout: no shift key, a long-vowel key at the end of
 * the third row, and Japanese punctuation next to the space bar.
 */
package org.fcitx.fcitx5.android.input.keyboard

import android.annotation.SuppressLint
import android.content.Context
import org.fcitx.fcitx5.android.data.theme.Theme

/** Long-vowel mark key: sends "-" to the engine, which Anthy turns into the mark. */
class LongVowelKey : KeyDef(
    Appearance.Text(
        displayText = "\u30fc",
        textSize = 23f,
        percentWidth = 0.1f
    ),
    setOf(
        Behavior.Press(KeyAction.FcitxKeyAction("-"))
    ),
    arrayOf(
        Popup.Preview("\u30fc")
    )
)

@SuppressLint("ViewConstructor")
class JapaneseKeyboard(
    context: Context,
    theme: Theme
) : TextKeyboard(context, theme, Layout) {

    companion object {
        const val Name = "Japanese"

        private val Base = TextKeyboard.Layout

        val Layout: List<List<KeyDef>> = listOf(
            // number row and q..p row are the same as the English layout
            Base[0],
            Base[1],
            // a..l + long-vowel mark
            Base[2] + LongVowelKey(),
            // z..m (no shift key) + wide backspace
            Base[3].drop(1).dropLast(1) + BackspaceKey(0.2f),
            listOf(
                LanguageKey(),
                LayoutSwitchKey("1@#", SymbolKeyboard.Name1, 0.1f),
                CommitKey("\u3001"),
                SpaceKey(),
                CommitKey("\u3002"),
                ReturnKey()
            )
        )
    }
}
