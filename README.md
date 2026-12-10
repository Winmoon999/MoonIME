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
到 **Releases** 下載三個 APK：

| APK | 作用 |
|---|---|
| MoonIME | 輸入法本體 |
| MoonIMEChewing | 注音外掛 |
| MoonIMEAnthy | 日文外掛（GPL-2.0-or-later） |

1. 安裝主程式與你要的外掛（兩個外掛互不相依）。
2. 開啟 MoonIME，依指示啟用輸入法並切換。
3. 安裝外掛後，請到 MoonIME 的「外掛」頁確認外掛已載入（必要時重新載入）。

> 需要 ARM64 手機（`arm64-v8a`）。三個 APK 必須用**同一把**簽章金鑰簽署。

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
