# NOTICE — 版權、授權與修改說明

本專案 **MoonIME (Fcitx5 ZenUI Layout Fork)** 是 [Fcitx5 for Android](https://github.com/fcitx5-android/fcitx5-android)（小企鵝輸入法）的**非官方修改版（fork）**，並修改其注音（Chewing）與日文（Anthy）外掛。
App 名稱為 **MoonIME**，套件名稱為 `com.winmoon.zhuyinkb`（與原版不同，可並存，外掛不會互相誤裝）。
原作者的版權與授權全部保留；本專案**不是**官方版本，也**與 ASUS、ROG、ZenUI、Fcitx 官方專案無任何關係**。

Copyright 2026 Winmoon — 僅限本專案新增或修改的部分；授權與被修改的原檔案相同（見下表）。

## 1. 基於哪個版本

- 上游：<https://github.com/fcitx5-android/fcitx5-android>
- 提交：`eb5b50216e70484a009933d9519db76005f1faf3`（版本 0.1.3 之後第 12 個提交）
- 子模組版本由該提交固定；本專案不重新散佈上游原始碼，只提供「修改過的檔案」（`overlay/` 資料夾）。

## 2. 使用到的元件與授權

| 元件 | 授權 | 備註 |
|---|---|---|
| Fcitx5 for Android 主程式 | LGPL-2.1（程式檔頭標示 LGPL-2.1-or-later） | 全文見 `LICENSE` |
| fcitx5 核心、libime | LGPL-2.1-or-later | 上游子模組 |
| fcitx5-chinese-addons（主程式內建） | GPL-2.0-or-later 與 LGPL-2.1-or-later 雙列 | 沿用上游說明 |
| fcitx5-chewing 5.1.13（注音外掛） | LGPL-2.1-or-later | |
| libchewing 0.11.0 | LGPL-2.1-only | 預編譯，來自上游 `prebuilt` |
| 詞庫 `tsi.dat`／`word.dat` | 由 libchewing 資料（Copyright 2025 libchewing Core Team，LGPL-2.1-or-later）修改而來 | 見 `docs/DICTIONARY.md` |
| fcitx5-anthy 5.1.11（日文外掛） | **GPL-2.0-or-later** | 全文見 `LICENSES/GPL-2.0-or-later.txt` |
| anthy-unicode（程式碼） | LGPL-2.1-or-later | |
| alt-cannadic 字典（編入 `anthy.dic`） | **GPL-2** | |
| boost／lua／OpenCC | BSL-1.0／MIT／Apache-2.0 | |
| 其他函式庫 | 見原始碼中 `app/licenses/libraries/*.json`，也顯示在 App「關於 → 授權」頁 | |

### 發佈方式與授權的關係

- **日文外掛 APK（Anthy）整包以 GPL-2.0-or-later 發佈**，原始碼取得方式見本文件第 1、4 節。
- **主程式與注音外掛 APK 以 LGPL-2.1-or-later（含上述各元件授權）發佈。**
- 主程式、注音外掛、日文外掛是三個獨立的 APK，彼此以 Android 的外掛機制溝通。這是作者對架構的理解，**不是法律意見**。

## 3. 本專案修改或新增的檔案

所有檔案都放在 `overlay/`（路徑與上游專案相同），每個被修改的上游檔案都已加上「Modified by Winmoon」標註。

**新增的檔案（本專案自行撰寫）**
- `.../input/keyboard/ZhuyinKeyboard.kt`、`JapaneseKeyboard.kt`、`SymbolKeyboard.kt`：注音、日文、符號鍵盤版面（含注音鍵長按的小寫／大寫／注音彈出列）
- `plugin/chewing/.../fcitx5-chewing/src/zhuyin_autosyl.h`：免打聲調的自動斷音節
- `plugin/chewing/.../fcitx5-chewing/src/single_freq.h`：由 libchewing 詞庫離線產生的單字常用度表

**修改的上游檔案**
- 輸入流程與候選列：`FcitxInputMethodService.kt`、`InputView.kt`、`PreeditComponent.kt`、`KawaiiBarComponent.kt`、`IdleUi.kt`、`ButtonsBarUi.kt`
- 鍵盤與按鍵：`BaseKeyboard.kt`、`CommonKeyActionListener.kt`、`KeyAction.kt`、`KeyboardWindow.kt`、`KeyDef.kt`、`KeyDefPreset.kt`、`KeyView.kt`、`NumberKeyboard.kt`、`TextKeyboard.kt`、`PopupComponent.kt`、`PopupKeyboardUi.kt`（長按彈出列）、`PickerPageUi.kt`（顏文字頁加 Backspace）
- 注音外掛：`eim.cpp`、`eim.h`（連續打注音、候選排序、前綴選字）
- 日文外掛：`state.cpp`、`config.h`（即時轉換、由前面開始選字、刪除後重新整理候選）
- 套件名稱與外掛探索：`app/build.gradle.kts`、`plugin/chewing/build.gradle.kts`、`plugin/anthy/build.gradle.kts`、`AndroidPluginAppConventionPlugin.kt`、`PluginDescriptor.kt`、`lib/plugin-base/.../AndroidManifest.xml`（套件名稱改為 `com.winmoon.zhuyinkb`）
- App 名稱：各語系 `strings.xml`（改為 MoonIME）
- App 圖示：`ic_launcher*`（`drawable/`、`mipmap-*`）。月亮與鍵盤的圖示由 Winmoon 自行繪製，取代上游的企鵝圖示；外掛 APK 仍使用上游的通用外掛圖示。
- 建置：`build.gradle.kts`（APK 複製到 `apk/` 的輔助工作）、`gradle.properties`（固定版本名稱）、`Versions.kt`、`ProjectExtensions.kt`（release 簽章可讀取專案根目錄、不上傳的 `keystore.properties`）、`AndroidAppConventionPlugin.kt`、`app/src/main/cpp/CMakeLists.txt`
- 資料：`tsi.dat`、`word.dat`（見 `docs/DICTIONARY.md`）

## 4. 如何取得完整原始碼

1. 上游專案與子模組（網址見上游 `.gitmodules`）。
2. 本專案的 `overlay/`，用 `scripts/apply-overlay.bat`（或 `.sh`）覆蓋到上游原始碼上。
3. 步驟見 `README.md`。

## 5. 商標與免責

- 「ASUS」「ROG」「ZenUI」為華碩電腦（ASUSTeK Computer Inc.）的商標；「Fcitx」為其專案名稱。本專案名稱與說明文字中提到它們，僅用來描述版面與操作習慣的參考對象及本專案的來源，並非隸屬或背書關係；本專案不是 Fcitx 官方版本，也不是華碩產品。
- 本專案沒有使用任何來自華碩輸入法的程式碼、圖示、字型或其他資源。
- 本軟體按「現狀」提供，不附任何明示或默示的保證；使用風險自負（見各授權全文）。
