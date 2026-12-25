[English](../../README.md) · [한국어](ko.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · **Español** · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

# Teclado multilingüe para Nintendo 3DS

Sustituye el teclado en pantalla de la 3DS por uno con el mismo aspecto que permite escribir en muchos más idiomas, en los juegos, el menú HOME, la Configuración de la consola y el navegador.

**[Guía paso a paso](../tutorial/es.md)**: instalación y uso, con imágenes.

| Coreano | Japonés | Chino |
|---|---|---|
| ![Korean](../images/type-korean.png) | ![Japanese](../images/type-japanese.png) | ![Chinese](../images/type-chinese.png) |
| **Ruso** | **Coreano, teclas de teléfono** | **Símbolos** |
| ![Russian](../images/type-russian.png) | ![Korean, phone keys](../images/type-cheonjiin.png) | ![Symbols](../images/type-symbols.png) |

Capturas hechas en una 3DS coreana real al poner nombre a una carpeta del menú HOME. Las demás imágenes de esta página son de un emulador:

![English](../images/real-english.png) ![Korean, phone keys](../images/real-cheonjiin.png)

Algunas de las páginas de símbolos:

| Monedas y flechas | Notas musicales, estrellas y fracciones | Puntuación de Asia oriental |
|---|---|---|
| ![Currency and arrows](../images/symbols-currency.png) | ![Music notes, stars and fractions](../images/symbols-music.png) | ![East Asian punctuation](../images/symbols-cjk.png) |
| **Matemáticas** | **Botones e iconos de 3DS** | **Más botones y manos** |
| ![Mathematics](../images/symbols-math.png) | ![3DS buttons and icons](../images/symbols-icons.png) | ![More buttons and hands](../images/symbols-hands.png) |

Elegir idiomas en **Multilingual Keyboard Settings**:

![Multilingual Keyboard Settings](../images/settings-es.png) ![Language of the app](../images/settings-languages.png)

## Qué hace

- Coreano (2-beolsik, Cheonjiin), inglés, japonés (romaji, tabla de 50 sonidos, teclas de teléfono), chino (pinyin, zhuyin, cangjie), ruso, acentos europeos, símbolos e iconos de la 3DS
- Conversión a kanji y a chino sin conexión a Internet
- Una sola descarga para consolas de todas las regiones, tanto modelos antiguos como New 3DS / 2DS
- Una aplicación de ajustes, **Multilingual Keyboard Settings**, en 12 idiomas
- No se escribe nada en la memoria interna de la consola (NAND). Basta con borrar una carpeta de la tarjeta SD para recuperar el teclado original. Si a la consola le falta una fuente necesaria, la aplicación pregunta primero y luego instala la original desde el servidor de actualizaciones de Nintendo (requiere Wi-Fi). Si la fuente coreana de la consola fue sustituida por otra que el teclado no puede usar, la aplicación ofrece restaurar la original (función de prueba). Solo en estos dos casos escribe en la memoria de la consola, y solo si aceptas.

## Instalación en resumen

1. Necesitas una consola con [Luma3DS](https://github.com/LumaTeam/Luma3DS).
2. Descarga el zip desde **Releases** y copia `luma` y `3ds` en la raíz de la tarjeta SD.
3. Enciende la consola manteniendo pulsado SELECT, activa **Enable game patching** y pulsa START.
4. Abre **Multilingual Keyboard Settings** desde el Homebrew Launcher, elige tus idiomas y guarda.

**¿Ya usas otro teclado modificado,** por ejemplo [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard)? Nuestro teclado también funciona con ese instalado; solo cambia el aspecto. Aun así puede haber conflictos: si algo no funciona bien, quita ese otro teclado siguiendo [sus propias instrucciones de desinstalación](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall). No te limites a borrar el título del teclado con FBI. La sección 6 de la guía explica las dos opciones.

## Consolas probadas

| Consola | Versión del sistema | Luma3DS | Qué se probó |
|---|---|---|---|
| New 3DS (EE. UU.) | 11.17.0-50U | 13.3.3 | esta versión: nombres de carpetas en el menú HOME, pestaña Phone, pestaña de símbolos |
| 3DS antigua (Corea) | 11.16.0-42K | 13.5 | una versión algo anterior: nombres de carpetas, Configuración de la consola, Navegador de Internet, Multilingual Keyboard Settings |

Los textos de la aplicación de ajustes se revisaron después de estas pruebas. Los textos nuevos solo se han comprobado en un emulador.

**No se ha probado nada más en una consola real.** Las consolas japonesas, europeas / australianas, chinas y taiwanesas se probaron solo en un emulador. No se probaron otros modelos ni otras versiones del sistema o de Luma3DS.

Si lo pruebas en otra consola, abre una issue y cuéntanos qué tal te ha ido.

## Sin archivos de Nintendo

Mientras funciona, el teclado lee las imágenes, los sonidos y las letras del teclado original de tu propia consola. Ni este repositorio ni la descarga los contienen. (Las capturas solo muestran cómo se ve en una consola). No adjuntes archivos de ese tipo a ninguna issue.

## Cómo funciona

Cómo ocupa nuestro programa el lugar del teclado original, cómo usa las imágenes de tu consola y cómo las teclas se convierten en texto en cada idioma.

**[Leer cómo funciona](../how-it-works/es.md)**

## Para desarrolladores

Consulta [docs/BUILD.md](../BUILD.md) (en inglés).

| Carpeta | Contenido |
|---|---|
| `applet/` | el teclado en sí |
| `settings/` | Multilingual Keyboard Settings |
| `ime/` | motor de escritura (C99 puro, también funciona en un PC) y scripts de los diccionarios |
| `tools/` | crea los archivos para la tarjeta SD |
| `tests/` | pruebas que se ejecutan en un PC |

## Licencia

El código está bajo la [MIT License](../../LICENSE). Las bibliotecas y los diccionarios tienen sus propias licencias: [THIRD_PARTY.md](../../THIRD_PARTY.md), [ime/DICTIONARIES.md](../../ime/DICTIONARIES.md).

Este es un proyecto de fans no oficial. No está hecho ni respaldado por Nintendo. Nintendo 3DS es una marca de Nintendo. Úsalo bajo tu propia responsabilidad y guarda una copia de seguridad.
