# Teclado multilingue para Nintendo 3DS

[한국어](ko.md) · [English](en.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · [Español](es.md) · **Português** · [Nederlands](nl.md) · [Русский](ru.md)

Este programa substitui o teclado no ecrã da 3DS. Tem o mesmo aspeto do original, abre nos mesmos sítios (jogos, Menu HOME, Definições da Consola, navegador) e permite escrever em muito mais línguas.

![Teclado multilingue para Nintendo 3DS](../images/keyboard-pt.png)

- Coreano, inglês, japonês, chinês (pinyin, zhuyin, cangjie), russo e acentos europeus
- Conversão para kanji e para chinês, símbolos e ícones da 3DS
- Uma só transferência para todas as regiões, modelos antigos e New 3DS / 2DS
- Nada é escrito na memória interna da consola (NAND). Basta apagar uma pasta para o teclado original voltar

## 1. O que é preciso

- Uma consola com **Luma3DS** (custom firmware). Se ainda não o tens, segue primeiro [3ds.hacks.guide](https://3ds.hacks.guide/)
- Cerca de 40 MB livres no cartão SD
- Uma forma de copiar ficheiros para o cartão SD (leitor de cartões ou aplicação FTP)

## 2. Faz uma cópia de segurança

Copia para o PC a pasta `luma` do cartão SD. Se nunca fizeste uma cópia de segurança da NAND com o GodMode9, esta é uma boa altura para a fazer; guarda-a num lugar seguro.

## 3. Instalação

1. Transfere `multilingual-keyboard-3ds-v1.1.zip` da página Releases e extrai os ficheiros.
2. Desliga a consola e põe o cartão SD no PC.
3. Copia as pastas `luma` e `3ds` do zip para a raiz do cartão SD. Se te for perguntado, junta as pastas.
4. Volta a pôr o cartão SD na consola. **Mantém SELECT premido** enquanto ligas a consola.
5. No menu do Luma3DS, ativa **Enable game patching** e prime START para guardar.
6. Abre qualquer sítio onde se escreva texto, por exemplo o nome de uma pasta no Menu HOME. Aparece o novo teclado.

O zip contém uma pasta por região. A consola só usa a sua; podes deixar as outras.

## 4. Escolhe as línguas

1. Abre o Homebrew Launcher e inicia **Multilingual Keyboard Settings**.
2. Toca numa linha para a selecionar e toca outra vez para a ligar ou desligar. ▲▼ muda a ordem, [Inicial] põe-na em primeiro lugar.
3. Toca em **Guardar**. Da primeira vez pode demorar alguns segundos, porque são preparadas letras de outros países.
4. Toca em **Testar teclado** para experimentar. Para mudar a língua desta aplicação, usa [Idioma].

![Multilingual Keyboard Settings](../images/settings-pt.png)

## 5. Como se usa

- **Tecla do globo** ou **L / R**: língua seguinte. Se houver espaço, aparecem também botões de cada língua por cima das teclas
- **B** apaga, **Y** é o espaço, **START** é OK, **SELECT** cancela, esquerda e direita movem o cursor
- Japonês e chinês: escreve a pronúncia e toca numa palavra na linha por cima das teclas
- Inglês, símbolos, ícones e letras de largura total estão sempre disponíveis

## 6. Se já instalaste outro teclado modificado

Exemplo: [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard). Instala-se com o FBI e substitui o teclado original dentro da consola. O nosso vai buscar as imagens e as cores ao teclado que está na consola, por isso verias as cores e alguns textos do teclado modificado. Tens duas opções.

**O nosso teclado também funciona com o outro instalado.** Mesmo assim pode haver conflitos: se algo não funcionar bem, remove o teclado modificado como explicado abaixo.

> **Não apagues simplesmente o título do teclado com o FBI.** Os jogos e o Menu HOME poderiam deixar de conseguir abrir qualquer teclado. Apaga-o só se o guia desse projeto o pedir, e nesse caso segue o guia até ao fim.

**Forma fácil:** deixa-o ficar e instala o nosso como explicado acima. Tudo funciona, só muda o aspeto.

**Voltar ao aspeto original:** remove primeiro o teclado modificado com o guia do seu próprio projeto. Para o Coool Custom Keyboard:

1. Abre a secção [How to uninstall?](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall) na página do projeto e mantém-na aberta enquanto trabalhas.
2. **Primeiro método, o mais fácil:** abre o FBI, escolhe SD, vai a `gm9/customkyb`, escolhe `Keyboard_Original.cia` e instala-o. Este ficheiro foi criado quando o teclado modificado foi instalado.
3. **Se esse ficheiro já não existir**, usa o segundo ou o terceiro método da mesma página. O terceiro instala o original por cima sem apagar nada. O segundo apaga primeiro o teclado, por isso, logo a seguir, tens de concluir a atualização do sistema em modo de recuperação.
4. Reinicia a consola. Deve aparecer o teclado original. Se já instalaste o nosso, desativa por um momento Enable game patching para confirmar.
5. Instala agora o nosso teclado como explicado acima.

Estes passos vêm da página desse projeto e não os experimentámos. Se a página disser outra coisa, segue a página. Usas outro teclado modificado? Procura o guia de remoção no projeto dele. Se não houver, usa a forma fácil.

## 7. Desligar ou remover

Apaga ou muda o nome da pasta da tua região no cartão SD. Da próxima vez que ligares a consola, volta o teclado original. As tuas definições estão em `3ds/ukbd`; também podes apagar essa pasta.

| Região | Pasta |
|---|---|
| JPN | `luma/titles/000400300000C002` |
| USA | `luma/titles/000400300000C802` |
| EUR / AUS | `luma/titles/000400300000D002` |
| CHN | `luma/titles/000400300000D802` |
| KOR | `luma/titles/000400300000DE02` |
| TWN | `luma/titles/000400300000E402` |

## 8. Se algo correr mal

**O teclado continua igual ao de antes**  
Verifica se Enable game patching está ativado e se os ficheiros estão diretamente em `luma/titles/` e não noutra pasta lá dentro.

**A consola bloqueia quando o teclado abre**  
Mantém premido o botão POWER para a desligar. Na pasta da tua região só devem estar `code.bin` e `exheader.bin`. Apaga os outros ficheiros que lá estiverem, como `code.ips` ou uma pasta `romfs` de outro patch.

**As letras aparecem corrompidas ou como ?**  
Apaga a pasta `3ds/ukbd/cache` e toca outra vez em Guardar no Multilingual Keyboard Settings. Se faltar na consola um tipo de letra necessário, a aplicação pergunta primeiro e depois instala o original a partir do servidor de atualizações da Nintendo (requer Wi-Fi). Se o tipo de letra coreano da consola foi substituído por outro que o teclado não consegue usar, a aplicação propõe repor o original (função de teste). Só nestes dois casos escreve na memória da consola, e só com o teu acordo.

**Não aparecem kanji nem palavras chinesas**  
Falta a pasta `3ds/ukbd/dict`. Copia-a do zip.

**Quero começar de novo**  
Apaga `3ds/ukbd/config.ini`.

## 9. Consolas testadas

Os testes em consolas reais foram feitos apenas com:

| Consola | Versão do sistema | Luma3DS | O que foi testado |
|---|---|---|---|
| New 3DS (EUA) | 11.17.0-50U | 13.3.3 | Nomes de pastas no Menu HOME, separador Phone, separador de símbolos |
| 3DS de modelo antigo (Coreia) | 11.16.0-42K | 13.5 | Com uma versão um pouco anterior do teclado: nomes de pastas, Definições da Consola, navegador de Internet, a aplicação de definições |

**Mais nada foi testado numa consola real.** Outras regiões, modelos e versões foram, no máximo, experimentados num emulador ou por simulação. Faz primeiro uma cópia de segurança do cartão SD e, por favor, abre uma issue para nos contares como correu. A reparação automática adicionada na versão 1.1 só foi testada num PC, não numa consola.
