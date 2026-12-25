[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · **Português** · [Nederlands](nl.md) · [Русский](ru.md)

# Teclado multilingue para Nintendo 3DS

Substitui o teclado no ecrã da 3DS por um com o mesmo aspeto que permite escrever em muito mais línguas, nos jogos, no Menu HOME, nas Definições da Consola e no navegador.

**[Guia passo a passo](../tutorial/pt.md)**: instalação e utilização, com imagens.

| Coreano | Japonês | Chinês |
|---|---|---|
| ![Korean](../images/type-korean.png) | ![Japanese](../images/type-japanese.png) | ![Chinese](../images/type-chinese.png) |
| **Russo** | **Coreano, teclas de telefone** | **Símbolos** |
| ![Russian](../images/type-russian.png) | ![Korean, phone keys](../images/type-cheonjiin.png) | ![Symbols](../images/type-symbols.png) |

Capturas feitas numa 3DS coreana real ao dar nome a uma pasta do Menu HOME. As outras imagens desta página são de um emulador:

![English](../images/real-english.png) ![Korean, phone keys](../images/real-cheonjiin.png)

Algumas das páginas de símbolos:

| Moedas e setas | Notas musicais, estrelas e frações | Pontuação da Ásia Oriental |
|---|---|---|
| ![Currency and arrows](../images/symbols-currency.png) | ![Music notes, stars and fractions](../images/symbols-music.png) | ![East Asian punctuation](../images/symbols-cjk.png) |
| **Matemática** | **Botões e ícones da 3DS** | **Mais botões e mãos** |
| ![Mathematics](../images/symbols-math.png) | ![3DS buttons and icons](../images/symbols-icons.png) | ![More buttons and hands](../images/symbols-hands.png) |

Escolher línguas em **Multilingual Keyboard Settings**:

![Multilingual Keyboard Settings](../images/settings-pt.png) ![Language of the app](../images/settings-languages.png)

## O que faz

- Coreano (2-beolsik, Cheonjiin), inglês, japonês (romaji, tabela dos 50 sons, teclas de telefone), chinês (pinyin, zhuyin, cangjie), russo, acentos europeus, símbolos e ícones da 3DS
- Conversão para kanji e para chinês sem ligação à Internet
- Uma só transferência para consolas de todas as regiões, modelos antigos e New 3DS / 2DS
- Uma aplicação de definições, **Multilingual Keyboard Settings**, em 12 línguas
- Nada é escrito na memória interna da consola (NAND). Basta apagar uma pasta no cartão SD para o teclado original voltar. Se faltar na consola um tipo de letra necessário, a aplicação pergunta primeiro e depois instala o original a partir do servidor de atualizações da Nintendo (requer Wi-Fi). Se o tipo de letra coreano da consola foi substituído por outro que o teclado não consegue usar, a aplicação propõe repor o original (função de teste). Só nestes dois casos escreve na memória da consola, e só com o teu acordo.

## Instalação em resumo

1. Precisas de uma consola com [Luma3DS](https://github.com/LumaTeam/Luma3DS).
2. Transfere o zip em **Releases** e copia `luma` e `3ds` para a raiz do cartão SD.
3. Liga a consola mantendo SELECT premido, ativa **Enable game patching** e prime START.
4. Abre **Multilingual Keyboard Settings** no Homebrew Launcher, escolhe as tuas línguas e guarda.

**Já usas outro teclado modificado,** por exemplo o [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard)? O nosso teclado também funciona com ele instalado; só o aspeto muda. Ainda assim, pode haver conflitos: se algo não funcionar bem, remove esse outro teclado seguindo [as suas próprias instruções de desinstalação](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall). Não te limites a apagar o título do teclado com o FBI. A secção 6 do guia explica as duas opções.

## Consolas testadas

| Consola | Versão do sistema | Luma3DS | O que foi testado |
|---|---|---|---|
| New 3DS (EUA) | 11.17.0-50U | 13.3.3 | esta versão: nomes de pastas no Menu HOME, separador Phone, separador de símbolos |
| 3DS de modelo antigo (Coreia) | 11.16.0-42K | 13.5 | uma versão um pouco anterior: nomes de pastas, Definições da Consola, navegador de Internet, Multilingual Keyboard Settings |

Os textos da aplicação de definições foram revistos depois destes testes. Os novos textos só foram verificados num emulador.

**Mais nada foi testado numa consola real.** As consolas japonesas, europeias / australianas, chinesas e taiwanesas foram experimentadas apenas num emulador. Não foram experimentados outros modelos nem outras versões do sistema ou do Luma3DS.

Se experimentares noutra consola, abre uma issue para nos contares como correu.

## Sem ficheiros da Nintendo

Enquanto funciona, o teclado lê as imagens, os sons e as letras do teclado original da tua própria consola. Nem este repositório nem a transferência os contêm. (As capturas de ecrã só mostram o aspeto numa consola.) Não anexes ficheiros desses a issues.

## Como funciona

Como o nosso programa toma o lugar do teclado original, como usa as imagens da tua consola e como as teclas se transformam em texto em cada língua.

**[Ler como funciona](../how-it-works/pt.md)**

## Para programadores

Vê [docs/BUILD.md](../BUILD.md) (em inglês).

| Pasta | Conteúdo |
|---|---|
| `applet/` | o teclado em si |
| `settings/` | Multilingual Keyboard Settings |
| `ime/` | motor de escrita (C99 puro, também funciona num PC) e scripts dos dicionários |
| `tools/` | cria os ficheiros para o cartão SD |
| `tests/` | testes que correm num PC |

## Licença

O código está sob a [MIT License](../../LICENSE). As bibliotecas e os dicionários têm as suas próprias licenças: [THIRD_PARTY.md](../../THIRD_PARTY.md), [ime/DICTIONARIES.md](../../ime/DICTIONARIES.md).

Este é um projeto de fãs não oficial. Não é feito nem apoiado pela Nintendo. Nintendo 3DS é uma marca da Nintendo. Usa-o por tua conta e risco e guarda uma cópia de segurança.
