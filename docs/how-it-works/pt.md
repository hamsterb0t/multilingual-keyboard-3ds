# Como funciona o Teclado multilingue

[English](en.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · **Português** · [Nederlands](nl.md) · [Русский](ru.md)

Esta página explica como o teclado entra na consola, como pode ter o aspeto do original sem o conter e como funciona a escrita. Não precisas dela para usar o teclado. Para isso, vê o [guia](../tutorial/pt.md).

## 1. O teclado é um programa à parte

Numa 3DS, o teclado no ecrã não faz parte dos jogos. É um pequeno programa separado que está na memória da consola (NAND), o chamado **applet de biblioteca**. Quando um jogo, o Menu HOME ou as Definições da Consola precisam de um texto, ficam em pausa, iniciam este applet e esperam pela resposta. É por isso que substituir **um só** programa muda o teclado em todos os sítios onde é usado o teclado do sistema. Os jogos que desenham o seu próprio teclado não são afetados.

Cada região tem o seu próprio título de teclado:

| Região | ID de título |
|---|---|
| Japão | `000400300000C002` |
| EUA | `000400300000C802` |
| Europa, Austrália | `000400300000D002` |
| China | `000400300000D802` |
| Coreia | `000400300000DE02` |
| Taiwan | `000400300000E402` |

## 2. Como é substituído sem tocar na NAND

O [Luma3DS](https://github.com/LumaTeam/Luma3DS) procura em `luma/titles/<ID de título>/` quando carrega um programa (definição **Enable game patching**). Dois ficheiros dessa pasta substituem o programa na memória:

- `code.bin`: o nosso programa. É o mesmo para todas as regiões.
- `exheader.bin`: a descrição que o sistema lê antes de iniciar um programa: que tamanho têm as suas partes, que serviços do sistema pode usar e que importância tem em relação a outros programas.

Ambos são criados por `tools/make_exheader.py` apenas a partir do nosso próprio programa. A parte de dados do teclado original, o seu **RomFS**, não é substituída. Por isso, o nosso programa é executado com as imagens, os sons e os textos do original ao lado, como se fossem seus.

Sem a pasta no cartão SD, o Luma3DS volta a iniciar o teclado original.

## 3. A conversa com o jogo

O sistema define como um programa e o seu teclado comunicam. O nosso teclado tem de dizer as mesmas coisas pela mesma ordem que o original:

```
jogo                                   teclado
 │  "preciso de ti" + tamanho da imagem   │
 │ ─────────────────────────────────────→ │
 │  "aqui tens memória para a tua imagem" │
 │ ←───────────────────────────────────── │
 │  "início" + regras + mem. partilhada   │
 │ ─────────────────────────────────────→ │  escreves
 │         "este texto está bem?"         │  (só se o jogo quiser verificar)
 │ ←────────────────────────────────────→ │
 │     texto + que botão foi premido      │
 │ ←───────────────────────────────────── │
```

As regras dizem ao teclado quantas letras são permitidas, como se chamam os botões, que caracteres são proibidos, se o texto pode ficar vazio e se é uma palavra-passe. O nosso teclado cumpre-as tal como o original.

Aqui contam os pequenos pormenores. Alguns que só se notaram numa consola real:

- As Definições da Consola carregam o teclado com antecedência e podem nunca o usar. Ele tem de esperar sem limite de tempo e fechar logo que receba essa ordem; caso contrário, a consola fica com o ecrã preto.
- Todos os applets de biblioteca partilham cerca de 6 MB de memória. Um jogo pode voltar a abrir o teclado no momento em que ele fecha, por isso o nosso devolve a sua memória antes de dizer ao jogo que terminou. Se mesmo assim houver pouca memória, o seguinte espera até 3 segundos.
- Por cima de um jogo, o teclado baixa a sua própria prioridade. Caso contrário, a música de fundo ouvir-se-ia com estalidos.

## 4. É parecido com o original porque usa os ficheiros do original

O RomFS do teclado tem ficheiros nos formatos de disposição da Nintendo: BCLYT (o que está onde num ecrã), BCLIM (imagens), BCLAN (animações), MSBT (textos) e BCWAV (sons), agrupados em arquivos. O nosso programa contém os seus próprios pequenos leitores para estes formatos, escritos a partir de descrições dos formatos (`lyt.c`, `lfmt.c`, `bcwav.c`). Quando o teclado abre:

1. lê do RomFS as disposições das teclas e as imagens,
2. desenha-as com o chip gráfico,
3. escreve outras letras nas teclas,
4. acrescenta o que o original não tem, como a tecla do globo, que é desenhada pelo nosso programa.

As seis regiões têm quase os mesmos teclados, mas as suas partes têm outros nomes e algumas teclas estão noutros sítios. São adaptados aos nomes e sítios do teclado coreano, para que o resto do programa seja igual em todas as regiões.

É por isso que a transferência não contém imagens nem sons da Nintendo, e é por isso que o teclado mostra os textos dos seus botões na língua da tua consola.

## 5. Letras que a consola não tem

Uma consola tem na memória um tipo de letra partilhado, com as letras da sua própria região. O de uma consola americana não tem hangul e o de uma coreana não tem caracteres chineses. Os outros tipos de letra também estão na NAND, mas cada um ocupa cerca de 3 MB depois de descomprimido, mais do que o espaço que o teclado tem. Por isso:

1. O tipo de letra é descomprimido uma vez, pedaço a pedaço, para um ficheiro no cartão SD (`3ds/ukbd/cache`). O **Multilingual Keyboard Settings** faz isto quando guardas; caso contrário, é o teclado que o faz na primeira utilização. Se o [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) já tiver criado ficheiros destes, são usados esses.
2. Só as tabelas ficam na memória (cerca de 50 KB): onde está cada carácter e que largura tem.
3. A imagem de uma letra é lida do cartão SD quando é precisa e guardada numa pequena folha com as últimas letras usadas.

Cada carácter é procurado primeiro no tipo de letra partilhado e depois nos outros, numa ordem adequada à língua: com pinyin, primeiro o chinês simplificado; com zhuyin e cangjie, primeiro o chinês tradicional.

No entanto, um jogo mostra o teu texto só com o tipo de letra partilhado. O teclado consegue escrever caracteres que um jogo mostra depois como um quadrado ou um ponto de interrogação. O [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) ajuda nisso em jogos de outras regiões.

Além disso, o tipo de letra coreano só tem cerca de 2350 sílabas comuns, e não todas as 11 172. Se escreveres uma sílaba que lhe falta, o teclado escreve a parte que pode ser mostrada e o resto como uma letra solta, tal como o original: 닏 passa a 니ㄷ.

## 6. Das teclas ao texto

O motor de escrita em `ime/` está separado do ecrã. Recebe uma tecla de cada vez e guarda duas coisas: o texto que está terminado e o texto que ainda está a ser composto (sublinhado no ecrã). Não pede memória durante a execução e pode ser testado num PC.

**Coreano, 2-beolsik.** Uma sílaba tem uma consoante inicial, uma vogal e, por vezes, uma consoante final. O motor lembra-se destas três partes e decide a cada tecla:

| Tecla | Estado | Porquê |
|---|---|---|
| ㄱ | ㄱ | consoante inicial |
| ㅏ | 가 | vogal |
| ㄱ | 각 | por agora, a consoante final |
| ㅏ | 가 + 가 | uma vogal precisa de uma consoante inicial, por isso a consoante final ㄱ passa para a sílaba seguinte |

A tecla de apagar recua uma tecla, não uma sílaba, enquanto a sílaba não estiver terminada.

**Coreano, Cheonjiin.** As vogais são compostas com três traços (ㅣ ㆍ ㅡ), e as teclas das consoantes percorrem as suas letras quando são premidas outra vez: ㄱ → ㅋ → ㄲ. O motor guarda a sequência de traços e letras e, depois de cada tecla, volta a passá-la pelas regras do 2-beolsik.

**Japonês.** O romaji é primeiro convertido em kana (`k` + `a` → か). Com a tabela de kana (50 sons) e as teclas ao estilo de telemóvel, escreves os kana diretamente. Os kana são a **leitura**, que depois é procurada no dicionário.

**Chinês.** A leitura são os códigos de pinyin, zhuyin ou cangjie. Com pinyin, basta a primeira letra de cada sílaba para palavras de duas ou mais sílabas: um segundo dicionário tem estas formas abreviadas.

As letras **russas** estão nos seus sítios habituais. Para os **acentos europeus** há teclas mortas (`´` e depois `e` → é).

## 7. Conversão sem internet

Para o japonês e o chinês, o teclado mostra uma lista de candidatos para a leitura. A ordem é:

1. palavras que correspondem à leitura completa, primeiro as mais comuns,
2. em japonês, a própria leitura em hiragana e katakana,
3. palavras que correspondem só ao início. Se escolheres uma, o resto da leitura fica e é convertido a seguir.

Os dicionários têm até 15 MB, demasiado para a memória. Por isso, têm um formato próprio (`.imd`):

- As entradas estão ordenadas pela leitura e divididas em blocos de, no máximo, 4 KB.
- Um índice contém a primeira leitura de cada bloco. O motor divide o índice ao meio, uma e outra vez, até ficar um só bloco, e lê apenas esse bloco do cartão SD.
- Numa lista ordenada, as entradas vizinhas começam da mesma forma, por isso cada uma só diz quantas letras partilha com a anterior e depois contém o resto. Isto torna o ficheiro mais pequeno.

Desta forma, uma procura só precisa de algumas leituras curtas e de cerca de 5 KB de memória. A origem das palavras está indicada em [DICTIONARIES.md](../../ime/DICTIONARIES.md).

## 8. Definições

O **Multilingual Keyboard Settings** escreve em `3ds/ukbd/config.ini` as línguas escolhidas, a sua ordem e qual é a inicial. O teclado lê este ficheiro sempre que abre, por isso não é preciso reiniciar. A aplicação mantém as linhas que não conhece e escreve o novo ficheiro por completo antes de substituir o antigo.

O que escreves é entregue apenas ao programa que o pediu. O teclado não o guarda e não se liga à internet.

## 9. Limites

- Um programa que verifica ele próprio o seu texto pode, ainda assim, recusar caracteres que o teclado consegue escrever.
- Outro mod que também ponha um `code.bin` nas mesmas pastas não pode ser usado ao mesmo tempo. Um mod que é instalado como título de teclado modificado pode: o nosso programa é então executado com as imagens desse mod, e é por isso que só muda o aspeto.
- O que foi testado numa consola real, e o que não foi, está no [README](../../README.md#what-has-been-tested).

## Onde encontrar isto no código-fonte

| Assunto | Ficheiro |
|---|---|
| abertura, fecho, teclas, ecrã | `applet/source/main.c` |
| disposições e imagens | `applet/source/lyt.c`, `applet/source/lfmt.c` |
| letras de outros tipos de letra | `applet/source/xfont.c` |
| sons | `applet/source/snd.c`, `applet/source/bcwav.c` |
| coreano | `ime/src/hangul.c`, `ime/src/keypad_ko.c` |
| japonês, chinês | `ime/src/kana.c`, `ime/src/kana_pad.c`, `ime/src/zh.c` |
| candidatos e dicionários | `ime/src/reading.c`, `ime/src/dict.c` |
| ficheiros para o Luma3DS | `tools/make_exheader.py` |
