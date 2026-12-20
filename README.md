# MoonIME (Fcitx5 ZenUI Layout Fork)

**English summary:** MoonIME is an **unofficial fork** of [Fcitx5 for Android](https://github.com/fcitx5-android/fcitx5-android) (known in Chinese as 「小企鵝輸入法」). It adds a zhuyin (Chewing) and a Japanese (Anthy) keyboard whose layout and typing habits follow a commercial phone keyboard (ASUS ZenUI style): toneless continuous zhuyin typing, candidates shown only in the keyboard bar, front-first selection, and a long-press popup (lowercase / uppercase / zhuyin). It is **not** an official Fcitx5 release, it is **not** affiliated with the Fcitx project, the Fcitx5-Android authors, or with ASUS/ROG/ZenUI. It uses its own package name, so it installs side by side with the original and its plugins are never picked up by the original app (and vice versa). License: LGPL-2.1-or-later (Japanese plugin: GPL-2.0-or-later). See `NOTICE.md`.

## 這是什麼

**MoonIME 是「小企鵝輸入法」（Fcitx5 for Android）的非官方修改版（fork）。**
它不是從零開始寫的輸入法，核心引擎與大部分程式都來自原專案與其子專案；本專案只修改了鍵盤版面、輸入習慣與注音／日文外掛，詳見 [`NOTICE.md`](NOTICE.md)。

- App 名稱：**MoonIME**（手機上顯示的名稱，與原版的「Fcitx5」不同）。
- 套件名稱：主程式 `com.winmoon.zhuyinkb`，外掛 `com.winmoon.zhuyinkb.plugin.chewing`／`.anthy`。**與原版小企鵝不同**，所以可以和原版並存，外掛也不會被裝到原版去。
- 原專案：<https://github.com/fcitx5-android/fcitx5-android>（請支持原作者）。

## 主要修改

- **注音**：不用打聲調，連續輸入整串注音，自動斷音節、自動轉成詞句。縮寫式只打聲母（例如 ㄐㄑㄕ）也不會互相覆蓋。
- **候選字只顯示在鍵盤上方的候選列**，注音顯示在候選列上方；從最前面開始選字，一次選一段。
- Backspace 一次刪一個注音符號；一次最多 15 個字。
- **長按注音鍵**：跳出小寫、大寫、注音三格（標點與數字鍵為半形符號、注音兩格），滑到想要的格子再放開。
- 顏文字頁面加上 Backspace。
- **日文**（Anthy）：即時轉換、由前面開始選字。
- 鍵盤版面與操作習慣參考手機常見的注音鍵盤（ㄦ 在右上角）。

> 本專案與華碩（ASUS）、ROG、ZenUI、Fcitx 官方專案**沒有任何關係**，沒有使用華碩輸入法的程式碼或美術資源；「ZenUI」只用來描述版面參考的對象。詳見 `NOTICE.md`。

## 安裝（使用者）
到 **Releases** 下載 APK：

| APK | 作用 | 是否必裝 |
|---|---|---|
| MoonIME | 輸入法本體 | 必裝 |
| MoonIMEChewing | 注音外掛 | 要打注音就要裝 |
| MoonIMEAnthy | 日文外掛（GPL-2.0-or-later） | 要打日文才需要裝 |

> 需要 ARM64 手機（`arm64-v8a`）。三個 APK 必須用**同一把**簽章金鑰簽署，而且**版本號要一致**（例如都是 0.1.6）。

### 1. 安裝
1. 用手機瀏覽器開啟本頁的 **Releases**，下載要用的 APK。
2. 點開 APK 安裝；若系統詢問「是否允許從這個來源安裝」，請允許該瀏覽器或檔案管理員。
3. **先裝主程式 MoonIME，再裝外掛**（兩個外掛互不相依，順序不拘）。
4. 已裝過其他簽章的版本（例如自己編譯的除錯版）無法直接覆蓋，請先解除安裝。

### 2. 第一次使用（啟用 → 選取 → 確認外掛）
1. 開啟 **MoonIME** App，會出現設定精靈。第一頁寫「在語言與輸入設定中啟用 MoonIME」，按 **啟用輸入法**。
2. 在系統的「可用的螢幕小鍵盤」清單中，把 **MoonIME** 的開關打開。若系統跳出第三方輸入法的提醒，確認即可。
3. 返回精靈，按 **下一步**。第二頁寫「選取 MoonIME 作為您的預設輸入法」，按 **選取輸入法**，在清單中選 **MoonIME**，再按 **完成**。
4. **確認外掛已載入**：在 MoonIME App 的 **外掛程式** 頁，「已載入」底下應看到 `chewing`（新酷音，注音）與 `anthy`（日語）以及版本號。沒有看到的話，先確認外掛 APK 已安裝、版本與主程式一致，再重新載入外掛或重新開啟 MoonIME。
5. **確認輸入法清單**：在 **輸入法** 頁應有 **English**、**新酷音**、**Anthy** 三項；缺少的話，按右下角 **＋** 加入。
6. 到任何輸入框點一下叫出鍵盤，試打幾個字。用左下角的語言鍵（注／En／Jp）或上方工具列的語言按鈕切換輸入法。

### 3. 基本操作
- **注音**：不用打聲調，連續打完整串注音，從鍵盤上方的候選列點選要的字或詞，一次選一段。
- **上下滑**：字母鍵向下滑輸出小寫、向上滑輸出大寫；第一排向下滑輸出數字。
- **長按**：長按字母鍵跳出「小寫、大寫、注音」三格，長按數字或標點鍵跳出「半形符號、注音」兩格，滑到想要的格子再放開；放開前不滑動則選第一格。
- **日文**：切到 Anthy 後直接打羅馬字，即時轉換，由前面開始選字。

### 4. 常見問題
- **清單裡沒有 新酷音／Anthy**：外掛沒有載入。確認外掛已安裝、與主程式同版本、同一把簽章，再到「外掛程式」頁檢查。
- **看得到 MoonIME，但鍵盤沒有出現**：到系統的輸入法設定確認 MoonIME 已啟用，並且在打字時從輸入法切換選單選擇 MoonIME。
- **想換回原本的鍵盤**：用系統的輸入法切換選單（鍵盤上的切換圖示或導覽列的鍵盤圖示）。

## 隱私
依原始碼設定，本專案的 App **沒有宣告網路（INTERNET）權限**，不會把你的輸入內容傳到網路上。

## 自行編譯
需要上游專案的建置環境（Android Studio、NDK、CMake 等，請參考[上游 README](https://github.com/fcitx5-android/fcitx5-android#build) 的 Build 說明）。

```bat
git clone https://github.com/fcitx5-android/fcitx5-android.git
cd fcitx5-android
git checkout eb5b50216e70484a009933d9519db76005f1faf3
git submodule update --init --recursive
```

再把本專案的 `overlay` 覆蓋上去：

```bat
scripts\apply-overlay.bat "C:\path\to\fcitx5-android"
```

（Linux／macOS 用 `scripts/apply-overlay.sh`。）之後用 Android Studio 開啟該資料夾，Sync 後建置三個模組：`:app`、`:plugin:chewing`、`:plugin:anthy`。

## 授權
- 主程式與注音外掛：LGPL-2.1-or-later（全文見 `LICENSE`）。
- 日文外掛：GPL-2.0-or-later（全文見 `LICENSES/GPL-2.0-or-later.txt`）。
- 各元件授權與修改清單見 [`NOTICE.md`](NOTICE.md)；詞庫修改說明見 [`docs/DICTIONARY.md`](docs/DICTIONARY.md)。

Copyright 2026 Winmoon（僅限本專案新增或修改的部分）。

## 免責聲明
本軟體按「現狀」提供，不附任何保證；使用風險自負。
