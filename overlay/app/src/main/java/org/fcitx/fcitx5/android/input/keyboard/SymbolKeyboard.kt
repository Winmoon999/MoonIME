/*
 * SPDX-License-Identifier: LGPL-2.1-or-later
 * SPDX-FileCopyrightText: Copyright 2026 Winmoon
 *
 * Number + symbol panels (the "1@#" key).
 */
package org.fcitx.fcitx5.android.input.keyboard

import android.annotation.SuppressLint
import android.content.Context
import android.graphics.Typeface
import org.fcitx.fcitx5.android.R
import org.fcitx.fcitx5.android.core.InputMethodEntry
import org.fcitx.fcitx5.android.data.theme.Theme
import org.fcitx.fcitx5.android.input.keyboard.KeyDef.Appearance.Variant
import org.fcitx.fcitx5.android.input.popup.PopupAction
import splitties.views.imageResource

/** Bottom-left key of the symbol panel: shows the current language and returns to the letters. */
class LangBackKey : KeyDef(
    Appearance.Text(
        displayText = "En",
        textSize = 16f,
        textStyle = Typeface.BOLD,
        percentWidth = 0.2f,
        variant = Variant.Normal,
        viewId = R.id.button_lang
    ),
    setOf(
        Behavior.Press(KeyAction.LayoutSwitchAction(TextKeyboard.Name))
    ),
    null
)

/** A text key that switches to another panel (half/full width, pages). */
class ModeKey(label: String, target: String, width: Float = 0.1f, size: Float = 20f) : KeyDef(
    Appearance.Text(
        displayText = label,
        textSize = size,
        percentWidth = width,
        variant = Variant.Normal
    ),
    setOf(
        Behavior.Press(KeyAction.LayoutSwitchAction(target))
    ),
    null
)

/**
 * Symbol panels (plain Unicode characters). Every key commits its own label directly, same text size,
 * same white key style.
 *  - zhuyin / Japanese: SymbolPad (half width), SymbolPadFW (full width), SymbolPad2
 *  - English: SymbolPadEn, SymbolPadEn2 (no half/full width switch)
 */
@SuppressLint("ViewConstructor")
class SymbolKeyboard(
    context: Context,
    theme: Theme,
    name: String
) : BaseKeyboard(context, theme, layoutFor(name)) {

    companion object {
        // not "Symbol": that name belongs to PickerWindow.Key.Symbol
        const val Name1 = "SymbolPad"
        const val NameFW = "SymbolPadFW"
        const val Name2 = "SymbolPad2"
        const val NameEn1 = "SymbolPadEn"
        const val NameEn2 = "SymbolPadEn2"

        private val AllNames = setOf(Name1, NameFW, Name2, NameEn1, NameEn2)

        fun isPanel(name: String) = name in AllNames

        /** Name of the panel that matches [name]'s page for the given language group. */
        fun panelFor(name: String, english: Boolean): String {
            val second = name == Name2 || name == NameEn2
            return when {
                english -> if (second) NameEn2 else NameEn1
                name == NameEn1 -> Name1
                name == NameEn2 -> Name2
                else -> name
            }
        }

        // all symbol keys share one text size
        private const val SymbolTextSize = 23f

        private fun keys(vararg texts: String): List<KeyDef> =
            texts.map { NumKey(it, textSize = SymbolTextSize, percentWidth = 0.1f) }

        private fun k(t: String, w: Float = 0.1f): KeyDef =
            NumKey(t, textSize = SymbolTextSize, percentWidth = w)

        private fun digits() = keys("1", "2", "3", "4", "5", "6", "7", "8", "9", "0")

        private fun row4(first: KeyDef, mid: List<KeyDef>, w: Float): List<KeyDef> =
            listOf(first) + mid + listOf(BackspaceKey(w, Variant.Normal))

        private fun layoutFor(name: String): List<List<KeyDef>> = when (name) {
            Name1 -> listOf(
                digits(),
                keys("!", "@", "#", "$", "%", "^", "&", "*", "(", ")"),
                keys("~", "[", "]", "-", "+", "=", ":", ";", "\"", "'"),
                row4(
                    LayoutSwitchKey("1/2", Name2, 0.15f, Variant.Normal),
                    keys("{", "}", "<", ">", "_", ",", "."), 0.15f
                ),
                listOf(
                    LangBackKey(), ModeKey("\u25d0", NameFW), k("/"),
                    SpaceKey(), k("?"), ReturnKey(0.2f)
                )
            )
            NameFW -> listOf(
                keys("\uff11", "\uff12", "\uff13", "\uff14", "\uff15", "\uff16", "\uff17", "\uff18", "\uff19", "\uff10"),
                keys("\uff01", "\uff20", "\uff03", "\uff04", "\uff05", "\ufe3f", "\uff06", "\uff0a", "\uff08", "\uff09"),
                keys("\u300c", "\u300d", "\u300a", "\u300b", "\u3010", "\u3011", "\uff1a", "\uff1b", "\u301d", "\u301e"),
                row4(
                    LayoutSwitchKey("1/2", Name2, 0.15f, Variant.Normal),
                    keys("\u300e", "\u300f", "\u3001", "\u2026", "\uff3f", "\uff0c", "\uff0e"), 0.15f
                ),
                listOf(
                    LangBackKey(), ModeKey("\u25cf", Name1), k("\uff0c"),
                    SpaceKey(), k("\u3002"), k("\uff1f"), ReturnKey(0.2f)
                )
            )
            NameEn1 -> listOf(
                digits(),
                keys("!", "@", "#", "$", "%", "^", "&", "*", "(", ")"),
                keys("~", "[", "]", "-", "+", "=", ":", ";", "\"", "'"),
                row4(
                    LayoutSwitchKey("1/2", NameEn2, 0.15f, Variant.Normal),
                    keys("{", "}", "<", ">", "_", "?", "/"), 0.15f
                ),
                listOf(LangBackKey(), k(","), SpaceKey(), k("."), ReturnKey(0.2f))
            )
            else -> { // page 2 (zhuyin/Japanese: Name2, English: NameEn2)
                val english = name == NameEn2
                listOf(
                    keys("\u20ac", "\u00a5", "\u00a3", "\u03b2", "\u03bc", "\u2103", "\u2109", "\u00a7", "|", "\\"),
                    keys("\u00a9", "\u00ae", "\u2122", "\u00b7", "\u00b0", "\u00b2", "\u2191", "\u2193", "\u2190", "\u2192"),
                    keys("\u221a", "\u00a6", "\u00ab", "\u00bb", "\u25cf", "\u25cb", "\u25ce", "\u203b", "\u00bf", "\u00a1"),
                    row4(
                        LayoutSwitchKey("2/2", if (english) NameEn1 else Name1, 0.2f, Variant.Normal),
                        keys("`", "\u2014", "\u2605", "\u2606", "\u2661", "\u00f7"), 0.2f
                    ),
                    if (english) listOf(LangBackKey(), k(","), SpaceKey(), k("."), ReturnKey(0.2f))
                    else listOf(LangBackKey(), k("\uff0c"), SpaceKey(), k("\u3002"), ReturnKey(0.2f))
                )
            }
        }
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

    @SuppressLint("MissingSuperCall")
    override fun onPopupAction(action: PopupAction) {
        // no popups on this panel
    }
}
