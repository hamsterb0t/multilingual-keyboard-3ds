[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · **繁體中文** · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# 任天堂 3DS 多語言鍵盤

把 3DS 的螢幕鍵盤換成外觀相同、但能輸入更多語言的鍵盤，可在遊戲、HOME 選單、主機設定和瀏覽器中使用。

**[逐步教學](../tutorial/zh_tw.md)**：以圖文說明如何安裝和使用。

| 韓文 | 日文 | 中文 |
|---|---|---|
| ![Korean](../images/type-korean.png) | ![Japanese](../images/type-japanese.png) | ![Chinese](../images/type-chinese.png) |
| **俄文** | **韓文（手機鍵盤）** | **符號** |
| ![Russian](../images/type-russian.png) | ![Korean, phone keys](../images/type-cheonjiin.png) | ![Symbols](../images/type-symbols.png) |

以下畫面擷取自韓版 3DS 實機，正在為 HOME 選單的資料夾命名。本頁其他圖片來自模擬器：

![English](../images/real-english.png) ![Korean, phone keys](../images/real-cheonjiin.png)

部分符號頁面：

| 貨幣和箭頭 | 音符、星星和分數 | 中日韓標點 |
|---|---|---|
| ![Currency and arrows](../images/symbols-currency.png) | ![Music notes, stars and fractions](../images/symbols-music.png) | ![East Asian punctuation](../images/symbols-cjk.png) |
| **數學符號** | **3DS 按鍵和圖示** | **其他按鍵和手形圖示** |
| ![Mathematics](../images/symbols-math.png) | ![3DS buttons and icons](../images/symbols-icons.png) | ![More buttons and hands](../images/symbols-hands.png) |

在 **Multilingual Keyboard Settings** 中選擇語言：

![Multilingual Keyboard Settings](../images/settings-zh_tw.png) ![Language of the app](../images/settings-languages.png)

## 功能

- 韓文（二伐式、天地人）、英文、日文（羅馬字、五十音表、手機鍵盤）、中文（拼音、注音、倉頡）、俄文、歐洲語言的重音字母、符號和 3DS 圖示
- 不需連上網路的日文漢字轉換和中文選字
- 所有地區的主機、舊款和 New 3DS / 2DS 都使用同一個下載檔案
- 支援 12 種語言的設定應用程式 **Multilingual Keyboard Settings**
- 不寫入主機記憶體（NAND）。刪除 SD 卡上的一個資料夾就能恢復原本的鍵盤。如果主機缺少應用程式需要的字型，應用程式會先詢問，然後從任天堂更新伺服器下載並安裝原廠字型（需要 Wi-Fi）。如果主機的韓文字型已被換成鍵盤無法使用的字型，應用程式會詢問是否還原原廠字型（測試功能）。只有這兩種情況才會寫入主機記憶體，而且必須經你同意。

## 安裝概要

1. 需要一台裝有 [Luma3DS](https://github.com/LumaTeam/Luma3DS) 的主機。
2. 從 **Releases** 下載 zip，把 `luma` 和 `3ds` 複製到 SD 卡的根目錄。
3. 按住 SELECT 開機，開啟 **Enable game patching**，然後按 START。
4. 從 Homebrew Launcher 開啟 **Multilingual Keyboard Settings**，選擇語言並儲存。

**已經在使用其他自訂鍵盤？** 例如 [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard)。即使裝有它，我們的鍵盤也能運作，只是外觀不同。不過仍有可能發生衝突；如果運作不正常，請依照[該專案自己的移除說明](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall)移除它。不要直接用 FBI 刪除鍵盤程式（title）。教學第 6 節說明了這兩種做法。

## 實機測試環境

| 主機 | 系統版本 | Luma3DS | 測試內容 |
|---|---|---|---|
| New 3DS（美版） | 11.17.0-50U | 13.3.3 | 目前版本：HOME 選單的資料夾名稱、Phone 分頁、符號分頁 |
| 舊款 3DS（韓版） | 11.16.0-42K | 13.5 | 稍早的版本：資料夾名稱、主機設定、瀏覽器、Multilingual Keyboard Settings |

設定應用程式畫面的文字在這些測試之後修訂過，新文字只在模擬器中檢查過。

**其他環境都沒有在實機上測試過。** 日版、歐版／澳版、中國版和台版主機只在模擬器中試過。沒有試過其他機型以及其他版本的系統或 Luma3DS。

如果你在其他主機上試用了，請開一個 issue 告訴我們結果。

## 不含任天堂的檔案

鍵盤在執行時會從你自己的主機讀取原本鍵盤的圖片、聲音和文字。這個儲存庫和下載檔案都不包含它們。（螢幕截圖只是為了展示在主機上的樣子。）請不要把這類檔案附加到 issue 中。

## 運作原理

介紹我們的程式如何代替原本的鍵盤、如何使用主機裡的圖片，以及按鍵如何在各種語言中變成文字。

**[閱讀運作原理](../how-it-works/zh_tw.md)**

## 開發者資訊

請參閱 [docs/BUILD.md](../BUILD.md)（英文）。

| 資料夾 | 內容 |
|---|---|
| `applet/` | 鍵盤本身 |
| `settings/` | Multilingual Keyboard Settings |
| `ime/` | 輸入引擎（純 C99，也能在電腦上執行）和詞典腳本 |
| `tools/` | 製作 SD 卡上的檔案 |
| `tests/` | 在電腦上執行的測試 |

## 授權條款

程式碼採用 [MIT License](../../LICENSE)。各個函式庫和詞典有自己的授權條款：[THIRD_PARTY.md](../../THIRD_PARTY.md)、[ime/DICTIONARIES.md](../../ime/DICTIONARIES.md)。

這是非官方的愛好者專案，並非由任天堂製作或支援。Nintendo 3DS 是任天堂的商標。使用風險請自行承擔，並請做好備份。
