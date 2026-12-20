# Cómo funciona el Teclado multilingüe

[English](en.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · **Español** · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Esta página explica cómo entra el teclado en la consola, cómo puede tener el aspecto del original sin contenerlo y cómo funciona la escritura. No necesitas leerla para usar el teclado. Para eso está la [guía](../tutorial/es.md).

## 1. El teclado es un programa aparte

En una 3DS, el teclado en pantalla no forma parte de los juegos. Es un pequeño programa aparte que está en la memoria de la consola (NAND), lo que se llama un **applet de biblioteca**. Cuando un juego, el menú HOME o la Configuración de la consola necesitan un texto, se ponen en pausa, inician este applet y esperan la respuesta. Por eso, al sustituir **un solo** programa cambia el teclado en todos los sitios donde se usa el teclado del sistema. Los juegos que dibujan su propio teclado no se ven afectados.

Cada región tiene su propio título de teclado:

| Región | ID de título |
|---|---|
| Japón | `000400300000C002` |
| EE. UU. | `000400300000C802` |
| Europa, Australia | `000400300000D002` |
| China | `000400300000D802` |
| Corea | `000400300000DE02` |
| Taiwán | `000400300000E402` |

## 2. Cómo se sustituye sin tocar la NAND

[Luma3DS](https://github.com/LumaTeam/Luma3DS) mira en `luma/titles/<ID de título>/` cuando carga un programa (ajuste **Enable game patching**). Dos archivos de esa carpeta sustituyen el programa en la memoria:

- `code.bin`: nuestro programa. Es el mismo para todas las regiones.
- `exheader.bin`: la descripción que el sistema lee antes de iniciar un programa: qué tamaño tienen sus partes, qué servicios del sistema puede usar y qué importancia tiene frente a otros programas.

Los dos los crea `tools/make_exheader.py` únicamente a partir de nuestro propio programa. La parte de datos del teclado original, su **RomFS**, no se sustituye. Por eso, nuestro programa se ejecuta junto a las imágenes, los sonidos y los textos del original, como si fueran suyos.

Sin la carpeta en la tarjeta SD, Luma3DS vuelve a iniciar el teclado original.

## 3. La conversación con el juego

El sistema define cómo se comunican un programa y su teclado. Nuestro teclado tiene que decir lo mismo que el original y en el mismo orden:

```
juego                                  teclado
 │  «te necesito» + tamaño de su imagen   │
 │ ─────────────────────────────────────→ │
 │   «aquí tienes memoria para tu imagen» │
 │ ←───────────────────────────────────── │
 │  «inicio» + reglas + mem. compartida   │
 │ ─────────────────────────────────────→ │  escribes
 │        «¿está bien este texto?»        │  (solo si el juego quiere comprobarlo)
 │ ←────────────────────────────────────→ │
 │       texto + qué botón se pulsó       │
 │ ←───────────────────────────────────── │
```

Las reglas indican al teclado cuántas letras se permiten, cómo se llaman los botones, qué caracteres están prohibidos, si el texto puede quedar vacío y si es una contraseña. Nuestro teclado las cumple igual que el original.

Aquí importan los pequeños detalles. Estos son algunos que solo se vieron en una consola real:

- La Configuración de la consola carga el teclado por adelantado y puede que no lo use nunca. El teclado tiene que esperar sin límite de tiempo y cerrarse en cuanto se le indique; si no, la consola se queda con la pantalla en negro.
- Todos los applets de biblioteca comparten unos 6 MB de memoria. Un juego puede volver a abrir el teclado en cuanto se cierra, así que el nuestro devuelve su memoria antes de avisar al juego de que ha terminado. Si aun así falta memoria, el siguiente espera hasta 3 segundos.
- Cuando se abre sobre un juego, el teclado baja su propia prioridad. De lo contrario, la música de fondo se oiría con chasquidos.

## 4. Se parece al original porque usa los archivos del original

El RomFS del teclado tiene archivos en los formatos de diseño de Nintendo: BCLYT (qué hay en cada lugar de una pantalla), BCLIM (imágenes), BCLAN (animaciones), MSBT (textos) y BCWAV (sonidos), empaquetados en archivos contenedores. Nuestro programa contiene sus propios lectores pequeños para estos formatos, escritos a partir de descripciones de los formatos (`lyt.c`, `lfmt.c`, `bcwav.c`). Cuando se abre el teclado:

1. lee del RomFS las distribuciones de teclas y las imágenes,
2. las dibuja con el chip gráfico,
3. escribe otras letras en las teclas,
4. añade lo que el original no tiene, como la tecla del globo, que dibuja nuestro programa.

Las seis regiones tienen casi los mismos teclados, pero sus partes tienen otros nombres y algunas teclas están en otros lugares. Se adaptan a los nombres y lugares del coreano, para que el resto del programa sea igual en todas las regiones.

Por eso la descarga no contiene imágenes ni sonidos de Nintendo, y por eso el teclado muestra los textos de sus botones en el idioma de tu consola.

## 5. Caracteres que la consola no tiene

Una consola tiene en la memoria una fuente compartida, con los caracteres de su propia región. La de una consola americana no tiene hangul y la de una coreana no tiene caracteres chinos. Las demás fuentes también están en la NAND, pero cada una ocupa unos 3 MB una vez descomprimida, más de lo que cabe en la memoria del teclado. Por eso:

1. La fuente se descomprime una vez, trozo a trozo, en un archivo de la tarjeta SD (`3ds/ukbd/cache`). **Multilingual Keyboard Settings** lo hace cuando guardas; si no, lo hace el teclado la primera vez que se usa. Si [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) ya ha creado archivos de este tipo, se usan esos.
2. En la memoria solo se quedan las tablas (unos 50 KB): dónde está cada carácter y qué ancho tiene.
3. La imagen de un carácter se lee de la tarjeta SD cuando hace falta, y se guarda en una pequeña hoja con los últimos caracteres usados.

Cada carácter se busca primero en la fuente compartida y después en las demás, en un orden adecuado al idioma: con pinyin, primero el chino simplificado; con zhuyin y cangjie, primero el chino tradicional.

Sin embargo, un juego muestra tu texto solo con la fuente compartida. El teclado puede escribir caracteres que luego un juego muestra como un cuadro o un signo de interrogación. [FontSwap](https://github.com/hamsterb0t/fontswap-3ds) ayuda con eso en los juegos de otras regiones.

Además, la fuente coreana solo tiene unas 2350 sílabas comunes, no las 11 172. Si escribes una sílaba que no tiene, el teclado escribe la parte que se puede mostrar y el resto como una letra suelta, igual que el original: 닏 se convierte en 니ㄷ.

## 6. De las teclas al texto

El motor de escritura de `ime/` está separado de la pantalla. Recibe las teclas de una en una y guarda dos cosas: el texto terminado y el texto que aún se está componiendo (subrayado en la pantalla). No pide memoria mientras se ejecuta y se puede probar en un PC.

**Coreano, 2-beolsik.** Una sílaba tiene una consonante inicial, una vocal y, a veces, una consonante final. El motor recuerda estas tres partes y decide con cada tecla:

| Tecla | Estado | Por qué |
|---|---|---|
| ㄱ | ㄱ | consonante inicial |
| ㅏ | 가 | vocal |
| ㄱ | 각 | por ahora, la consonante final |
| ㅏ | 가 + 가 | una vocal necesita una consonante inicial, así que la última ㄱ pasa a la sílaba siguiente |

La tecla de borrar retrocede una tecla, no una sílaba, mientras la sílaba no esté terminada.

**Coreano, Cheonjiin.** Las vocales se componen con tres trazos (ㅣ ㆍ ㅡ), y las teclas de consonantes recorren sus letras cuando se vuelven a pulsar: ㄱ → ㅋ → ㄲ. El motor guarda la serie de trazos y letras y, después de cada tecla, la vuelve a pasar por las reglas de 2-beolsik.

**Japonés.** El romaji se convierte primero en kana (`k` + `a` → か). Con la tabla de kana (50 sonidos) y las teclas de estilo teléfono se escriben los kana directamente. Los kana son la **lectura**, que después se busca en el diccionario.

**Chino.** La lectura son los códigos de pinyin, zhuyin o cangjie. Con pinyin basta la primera letra de cada sílaba para las palabras de dos o más sílabas: un segundo diccionario contiene estas formas abreviadas.

Las letras **rusas** están en sus lugares habituales. Para los **acentos europeos** hay teclas muertas (`´` y luego `e` → é).

## 7. Conversión sin internet

Para el japonés y el chino, el teclado muestra una lista de candidatos para la lectura. El orden es:

1. palabras que coinciden con la lectura completa, primero las más comunes,
2. en japonés, la propia lectura en hiragana y katakana,
3. palabras que coinciden solo con el principio. Si eliges una, el resto de la lectura se queda y se convierte a continuación.

Los diccionarios ocupan hasta 15 MB, demasiado para la memoria. Por eso tienen un formato propio (`.imd`):

- Las entradas están ordenadas por lectura y divididas en bloques de 4 KB como máximo.
- Un índice contiene la primera lectura de cada bloque. El motor divide el índice por la mitad una y otra vez hasta que queda un bloque, y solo lee ese bloque de la tarjeta SD.
- En una lista ordenada, las entradas vecinas empiezan igual, así que cada una solo indica cuántas letras comparte con la anterior y luego contiene el resto. Esto reduce el tamaño del archivo.

De este modo, una búsqueda solo necesita unas pocas lecturas cortas y unos 5 KB de memoria. La procedencia de las palabras está en [DICTIONARIES.md](../../ime/DICTIONARIES.md).

## 8. Ajustes

**Multilingual Keyboard Settings** escribe en `3ds/ukbd/config.ini` los idiomas elegidos, su orden y cuál es el inicial. El teclado lee este archivo cada vez que se abre, así que no hace falta reiniciar. La aplicación conserva las líneas que no conoce y escribe el archivo nuevo completo antes de sustituir el anterior.

Lo que escribes se entrega solo al programa que lo ha pedido. El teclado no lo guarda y no se conecta a internet.

## 9. Límites

- Un programa que comprueba él mismo su texto puede rechazar caracteres que el teclado sí permite escribir.
- Otro mod que también ponga un `code.bin` en las mismas carpetas no se puede usar a la vez. Un mod que se instala como título de teclado modificado, sí: en ese caso, nuestro programa se ejecuta con las imágenes de ese mod, y por eso solo cambia el aspecto.
- Lo que se ha probado en una consola real, y lo que no, está en el [README](../../README.md#what-has-been-tested).

## Dónde encontrarlo en el código fuente

| Tema | Archivo |
|---|---|
| apertura, cierre, teclas, pantalla | `applet/source/main.c` |
| diseños e imágenes | `applet/source/lyt.c`, `applet/source/lfmt.c` |
| caracteres de otras fuentes | `applet/source/xfont.c` |
| sonidos | `applet/source/snd.c`, `applet/source/bcwav.c` |
| coreano | `ime/src/hangul.c`, `ime/src/keypad_ko.c` |
| japonés, chino | `ime/src/kana.c`, `ime/src/kana_pad.c`, `ime/src/zh.c` |
| candidatos y diccionarios | `ime/src/reading.c`, `ime/src/dict.c` |
| archivos para Luma3DS | `tools/make_exheader.py` |
