[English](../../README.md) · [한국어](ko.md) · **日本語** · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# ニンテンドー3DS用 多言語キーボード

3DSの画面キーボードを、見た目は同じで、はるかに多くの言語を入力できるものに置きかえます。ゲーム、HOMEメニュー、本体設定、インターネットブラウザーで使えます。

**[手順つきガイド](../tutorial/ja.md)**: インストールと使いかたを画像つきで説明しています。

| 韓国語 | 日本語 | 中国語 |
|---|---|---|
| ![Korean](../images/type-korean.png) | ![Japanese](../images/type-japanese.png) | ![Chinese](../images/type-chinese.png) |
| **ロシア語** | **韓国語(携帯電話式)** | **記号** |
| ![Russian](../images/type-russian.png) | ![Korean, phone keys](../images/type-cheonjiin.png) | ![Symbols](../images/type-symbols.png) |

韓国版3DSの実機で、HOMEメニューのフォルダー名を入力しているときに撮った画面です。このページのほかの画像はエミュレーターの画面です。

![English](../images/real-english.png) ![Korean, phone keys](../images/real-cheonjiin.png)

記号タブのページの一部です。

| 通貨と矢印 | 音符、星、分数 | 全角の句読点とかっこ |
|---|---|---|
| ![Currency and arrows](../images/symbols-currency.png) | ![Music notes, stars and fractions](../images/symbols-music.png) | ![East Asian punctuation](../images/symbols-cjk.png) |
| **数学記号** | **3DSのボタンとアイコン** | **ほかのボタンと手のマーク** |
| ![Mathematics](../images/symbols-math.png) | ![3DS buttons and icons](../images/symbols-icons.png) | ![More buttons and hands](../images/symbols-hands.png) |

**Multilingual Keyboard Settings** で言語を選ぶ画面:

![Multilingual Keyboard Settings](../images/settings-ja.png) ![Language of the app](../images/settings-languages.png)

## できること

- 韓国語(2ボル式、天地人)、英語、日本語(ローマ字、五十音表、携帯電話式)、中国語(ピンイン、注音、倉頡)、ロシア語、ヨーロッパのアクセント文字、記号、3DSのアイコン
- インターネットなしで使える漢字・中国語の変換
- どの地域の本体でも、旧型でもNew 3DS / 2DSでも、同じファイルひとつで使えます
- 12言語に対応した設定アプリ **Multilingual Keyboard Settings**
- 本体メモリー(NAND)には何も書きこみません。SDカードのフォルダーをひとつ消すだけで、元のキーボードに戻ります。必要なフォントが本体にないときは、アプリが確認したうえで、任天堂の更新サーバーから純正フォントをダウンロードしてインストールします(Wi-Fiが必要)。本体のハングルフォントが別のものに置きかえられていて、キーボードがそれを使えないときは、純正フォントに戻すかどうかを聞きます(試験的な機能)。本体メモリに書きこむのはこの2つの場合だけで、同意したときに限ります。

## インストールの流れ

1. [Luma3DS](https://github.com/LumaTeam/Luma3DS) が入った本体が必要です。
2. **Releases** からzipをダウンロードし、`luma` と `3ds` をSDカードのルート(いちばん上)にコピーします。
3. SELECTを押しながら電源を入れ、**Enable game patching** をオンにしてSTARTを押します。
4. Homebrew Launcherから **Multilingual Keyboard Settings** を開き、使う言語を選んで保存します。

[Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard) など、**別のカスタムキーボードをすでに使っていますか。** それがインストールされたままでも、このキーボードは動作し、違うのは見た目だけです。ただし競合する可能性はあるので、正しく動かないときは [そのプロジェクトのアンインストール手順](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall) に従って取りのぞいてください。FBIでキーボードのタイトルをそのまま削除しないでください。どちらの方法も、ガイドの6番の項目で説明しています。

## 実機テストの環境

| 本体 | 本体バージョン | Luma3DS | 確認した内容 |
|---|---|---|---|
| New 3DS(アメリカ版) | 11.17.0-50U | 13.3.3 | このバージョン: HOMEメニューのフォルダー名、Phoneタブ、記号タブ |
| 旧型3DS(韓国版) | 11.16.0-42K | 13.5 | 少し前のバージョン: フォルダー名、本体設定、インターネットブラウザー、Multilingual Keyboard Settings |

設定アプリの画面の文章は、このテストのあとに見直しました。新しい文章はエミュレーターでのみ確認しています。

**これ以外の環境は実機でテストしていません。** 日本版、ヨーロッパ・オーストラリア版、中国版、台湾版の本体は、エミュレーターでのみ試しました。ほかの機種や、ほかの本体バージョンやLuma3DSのバージョンは試していません。

ほかの本体で使ってみた結果は、issueで教えてください。

## 任天堂のファイルは含まれていません

このキーボードは、動作中に自分の本体から元のキーボードの画像、音、文字を読みこんで使います。このリポジトリにも配布ファイルにも、それらは入っていません。(画面写真は、本体での見えかたを示すためのものです。)そのようなファイルをissueに添付しないでください。

## しくみ

このプログラムが元のキーボードの代わりに動くしくみ、本体にある画像の使いかた、押したキーが言語ごとに文字になるまでを説明しています。

**[しくみを読む](../how-it-works/ja.md)**

## 開発者向け

[docs/BUILD.md](../BUILD.md)(英語)をご覧ください。

| フォルダー | 内容 |
|---|---|
| `applet/` | キーボード本体 |
| `settings/` | Multilingual Keyboard Settings |
| `ime/` | 入力エンジン(純粋なC99、PCでも動作)と辞書用スクリプト |
| `tools/` | SDカード用のファイルの作成 |
| `tests/` | PCで動かすテスト |

## ライセンス

コードは [MIT License](../../LICENSE) です。ライブラリと辞書にはそれぞれのライセンスがあります: [THIRD_PARTY.md](../../THIRD_PARTY.md)、[ime/DICTIONARIES.md](../../ime/DICTIONARIES.md)。

非公式のファンプロジェクトです。任天堂が制作・サポートするものではありません。ニンテンドー3DSは任天堂の商標です。自己責任で使い、バックアップを取っておいてください。
