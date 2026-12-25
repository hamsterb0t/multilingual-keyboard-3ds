[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · **简体中文** · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# 任天堂 3DS 多语言键盘

把 3DS 的屏幕键盘替换成外观相同、但能输入更多语言的键盘，可在游戏、HOME 菜单、主机设置和浏览器中使用。

**[分步教程](../tutorial/zh_cn.md)**：图文说明如何安装和使用。

| 韩语 | 日语 | 中文 |
|---|---|---|
| ![Korean](../images/type-korean.png) | ![Japanese](../images/type-japanese.png) | ![Chinese](../images/type-chinese.png) |
| **俄语** | **韩语（手机键盘）** | **符号** |
| ![Russian](../images/type-russian.png) | ![Korean, phone keys](../images/type-cheonjiin.png) | ![Symbols](../images/type-symbols.png) |

以下画面截自韩版 3DS 实机，正在为 HOME 菜单的文件夹命名。本页其他图片来自模拟器：

![English](../images/real-english.png) ![Korean, phone keys](../images/real-cheonjiin.png)

部分符号页面：

| 货币和箭头 | 音符、星星和分数 | 中日韩标点 |
|---|---|---|
| ![Currency and arrows](../images/symbols-currency.png) | ![Music notes, stars and fractions](../images/symbols-music.png) | ![East Asian punctuation](../images/symbols-cjk.png) |
| **数学符号** | **3DS 按键和图标** | **其他按键和手形图标** |
| ![Mathematics](../images/symbols-math.png) | ![3DS buttons and icons](../images/symbols-icons.png) | ![More buttons and hands](../images/symbols-hands.png) |

在 **Multilingual Keyboard Settings** 中选择语言：

![Multilingual Keyboard Settings](../images/settings-zh_cn.png) ![Language of the app](../images/settings-languages.png)

## 功能

- 韩语（二伐式、天地人）、英语、日语（罗马字、五十音表、手机键盘）、中文（拼音、注音、仓颉）、俄语、欧洲语言的带重音字母、符号和 3DS 图标
- 无需联网的日文汉字和中文转换
- 所有地区的主机、旧款 3DS 和 New 3DS / 2DS 都使用同一个下载文件
- 支持 12 种语言的设置应用 **Multilingual Keyboard Settings**
- 不写入主机内存（NAND）。删除 SD 卡上的一个文件夹就能恢复原来的键盘。如果主机缺少应用需要的字体，应用会先询问，然后从任天堂更新服务器下载并安装原装字体（需要 Wi-Fi）。如果主机的韩文字体已被换成键盘无法使用的字体，应用会询问是否恢复原装字体（测试功能）。只有这两种情况才会写入主机内存，而且必须经你同意。

## 安装概要

1. 需要一台装有 [Luma3DS](https://github.com/LumaTeam/Luma3DS) 的主机。
2. 从 **Releases** 下载 zip，把 `luma` 和 `3ds` 复制到 SD 卡根目录。
3. 按住 SELECT 开机，开启 **Enable game patching**，然后按 START。
4. 从 Homebrew Launcher 打开 **Multilingual Keyboard Settings**，选择语言并保存。

**已经在使用其他自定义键盘？** 例如 [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard)。即使装有它，我们的键盘也能工作，只是外观不同。不过仍有可能发生冲突；如果工作不正常，请按照[该项目自己的卸载说明](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall)移除它。不要直接用 FBI 删除键盘程序（title）。教程第 6 节说明了这两种做法。

## 实机测试环境

| 主机 | 系统版本 | Luma3DS | 测试内容 |
|---|---|---|---|
| New 3DS（美版） | 11.17.0-50U | 13.3.3 | 当前版本：HOME 菜单的文件夹名称、Phone 标签页、符号标签页 |
| 旧款 3DS（韩版） | 11.16.0-42K | 13.5 | 稍早的版本：文件夹名称、主机设置、浏览器、Multilingual Keyboard Settings |

设置应用界面的文字在这些测试之后做过修订，新文字只在模拟器中检查过。

**其他环境都没有在实机上测试过。** 日版、欧版／澳版、国行和台版主机只在模拟器中试过。没有试过其他机型以及其他版本的系统或 Luma3DS。

如果你在其他主机上试用了，请通过 issue 告诉我们结果。

## 不含任天堂的文件

键盘在运行时从你自己的主机中读取原键盘的图片、声音和文字。本仓库和下载文件都不包含它们。（截图只是为了展示在主机上的样子。）请不要把这类文件附加到 issue 中。

## 工作原理

介绍我们的程序如何代替原来的键盘、如何使用主机里的图片，以及按键如何在各种语言中变成文字。

**[阅读工作原理](../how-it-works/zh_cn.md)**

## 开发者信息

请参阅 [docs/BUILD.md](../BUILD.md)（英文）。

| 文件夹 | 内容 |
|---|---|
| `applet/` | 键盘本身 |
| `settings/` | Multilingual Keyboard Settings |
| `ime/` | 输入引擎（纯 C99，也能在电脑上运行）和词典脚本 |
| `tools/` | 制作 SD 卡上的文件 |
| `tests/` | 在电脑上运行的测试 |

## 许可证

代码采用 [MIT License](../../LICENSE)。各个库和词典有自己的许可证：[THIRD_PARTY.md](../../THIRD_PARTY.md)、[ime/DICTIONARIES.md](../../ime/DICTIONARIES.md)。

这是非官方的爱好者项目，并非由任天堂制作或支持。Nintendo 3DS 是任天堂的商标。使用风险自负，请做好备份。
