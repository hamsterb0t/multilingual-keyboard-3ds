# Teclado multilingüe para Nintendo 3DS

[한국어](ko.md) · [English](en.md) · [日本語](ja.md) · [简体中文](zh_cn.md) · [繁體中文](zh_tw.md) · [Français](fr.md) · [Deutsch](de.md) · [Italiano](it.md) · **Español** · [Português](pt.md) · [Nederlands](nl.md) · [Русский](ru.md)

Este programa sustituye el teclado en pantalla de la 3DS. Tiene el mismo aspecto que el original, se abre en los mismos sitios (juegos, menú HOME, Configuración de la consola, navegador) y permite escribir en muchos más idiomas.

![Teclado multilingüe para Nintendo 3DS](../images/keyboard-es.png)

- Coreano, inglés, japonés, chino (pinyin, zhuyin, cangjie), ruso y acentos europeos
- Conversión a kanji y a chino, símbolos e iconos de la 3DS
- Una sola descarga para consolas de todas las regiones, tanto modelos antiguos como New 3DS / 2DS
- No se escribe nada en la memoria interna de la consola (NAND). Basta con borrar una carpeta para recuperar el teclado original

## 1. Qué necesitas

- Una consola con **Luma3DS** (custom firmware). Si aún no lo tienes, sigue primero [3ds.hacks.guide](https://3ds.hacks.guide/)
- Unos 40 MB libres en la tarjeta SD
- Una forma de copiar archivos a la tarjeta SD (un lector de tarjetas o una aplicación FTP)

## 2. Haz una copia de seguridad

Copia en tu PC la carpeta `luma` de la tarjeta SD. Si nunca has hecho una copia de seguridad de la NAND con GodMode9, este es un buen momento para hacerla; guárdala en un lugar seguro.

## 3. Instalación

1. Descarga `multilingual-keyboard-3ds-v1.1.zip` de la página Releases y descomprímelo.
2. Apaga la consola e inserta la tarjeta SD en el PC.
3. Copia las carpetas `luma` y `3ds` del zip a la raíz de la tarjeta SD. Si se te pregunta, combina las carpetas.
4. Vuelve a insertar la tarjeta SD en la consola. **Mantén pulsado SELECT** mientras la enciendes.
5. En el menú de Luma3DS, activa **Enable game patching** y pulsa START para guardar.
6. Abre cualquier sitio donde haya que escribir, por ejemplo el nombre de una carpeta del menú HOME. Aparecerá el teclado nuevo.

El zip contiene una carpeta por región. La consola solo usa la de su región, así que puedes dejar las demás.

## 4. Elige tus idiomas

1. Abre el Homebrew Launcher e inicia **Multilingual Keyboard Settings**.
2. Toca una línea para seleccionarla y tócala otra vez para activarla o desactivarla. ▲▼ cambia el orden y [Inicial] la pone en primer lugar.
3. Toca **Guardar**. La primera vez puede tardar unos segundos, porque se preparan los caracteres de otros países.
4. Toca **Probar teclado** para comprobar que funciona. El idioma de esta aplicación se cambia con [Idioma].

![Multilingual Keyboard Settings](../images/settings-es.png)

## 5. Cómo se usa

- **Tecla del globo** o **L / R**: idioma siguiente. Si hay espacio, también aparecen botones de cada idioma encima de las teclas
- **B** borra, **Y** es el espacio, **START** acepta, **SELECT** cancela, izquierda y derecha mueven el cursor
- Japonés y chino: escribe la pronunciación y toca una palabra en la fila de encima de las teclas
- El inglés, los símbolos, los iconos y las letras de ancho completo están siempre disponibles

## 6. Si ya has instalado otro teclado modificado

Ejemplo: [Coool Custom Keyboard](https://github.com/cooolgamer/3DS-custom-keyboard). Se instala con FBI y sustituye el teclado original dentro de la consola. El nuestro toma las imágenes y los colores del teclado de la consola, así que, si lo dejas instalado, verás los colores y algunos textos del teclado modificado. Tienes dos opciones.

**Nuestro teclado funciona aunque el otro siga instalado.** Aun así, puede haber conflictos: si algo no funciona bien, quita el teclado modificado como se explica abajo.

> **No borres sin más el título del teclado con FBI.** Los juegos y el menú HOME podrían dejar de abrir cualquier teclado. Bórralo solo si la guía de ese proyecto te lo pide, y entonces sigue la guía hasta el final.

**Forma fácil:** déjalo e instala el nuestro como se explica arriba. Todo funciona, solo cambia el aspecto.

**Volver al aspecto original:** quita primero el teclado modificado con la guía de su propio proyecto. Para Coool Custom Keyboard:

1. Abre el apartado [How to uninstall?](https://github.com/cooolgamer/3DS-custom-keyboard#how-to-uninstall) de la página del proyecto y tenlo a la vista mientras sigues los pasos.
2. **Primer método, el más fácil:** abre FBI, elige SD, ve a `gm9/customkyb`, elige `Keyboard_Original.cia` e instálalo. Este archivo se creó al instalar el teclado modificado.
3. **Si ese archivo ya no está**, usa el segundo o el tercer método de la misma página. El tercero instala el teclado original encima del modificado sin borrar nada. El segundo borra primero el teclado, así que justo después tienes que terminar la actualización del sistema en modo de recuperación.
4. Reinicia la consola. Debe aparecer el teclado original. Si ya has instalado el nuestro, desactiva un momento Enable game patching para comprobarlo.
5. Ahora instala nuestro teclado como se explica arriba.

Estos pasos vienen de la página de ese proyecto y no los hemos probado nosotros. Si la página dice otra cosa, sigue la página. ¿Usas otro teclado modificado? Busca la guía para quitarlo en su proyecto. Si no la hay, usa la forma fácil.

## 7. Desactivar o quitar

Borra o cambia el nombre de la carpeta de tu región en la tarjeta SD. La próxima vez que enciendas la consola, volverá el teclado original. Tus ajustes están en `3ds/ukbd`; también puedes borrar esa carpeta.

| Región | Carpeta |
|---|---|
| JPN | `luma/titles/000400300000C002` |
| USA | `luma/titles/000400300000C802` |
| EUR / AUS | `luma/titles/000400300000D002` |
| CHN | `luma/titles/000400300000D802` |
| KOR | `luma/titles/000400300000DE02` |
| TWN | `luma/titles/000400300000E402` |

## 8. Si algo va mal

**El teclado se ve igual que antes**  
Comprueba que Enable game patching está activado y que los archivos están directamente en `luma/titles/` y no dentro de otra carpeta.

**La consola se cuelga al abrir el teclado**  
Mantén pulsado el botón POWER para apagarla. En la carpeta de tu región solo debe haber `code.bin` y `exheader.bin`. Borra cualquier otro archivo, como `code.ips` o una carpeta `romfs` de otro parche.

**Los caracteres se ven mal o aparecen como ?**  
Borra la carpeta `3ds/ukbd/cache` y toca otra vez Guardar en Multilingual Keyboard Settings. Si a la consola le falta una fuente necesaria, la aplicación pregunta primero y luego instala la original desde el servidor de actualizaciones de Nintendo (requiere Wi-Fi). Si la fuente coreana de la consola fue sustituida por otra que el teclado no puede usar, la aplicación ofrece restaurar la original (función de prueba). Solo en estos dos casos escribe en la memoria de la consola, y solo si aceptas.

**No aparecen kanji ni palabras chinas**  
Falta la carpeta `3ds/ukbd/dict`. Cópiala del zip.

**Quiero empezar de nuevo**  
Borra `3ds/ukbd/config.ini`.

## 9. Consolas probadas

Las pruebas en consolas reales se hicieron solo con:

| Consola | Versión del sistema | Luma3DS | Qué se probó |
|---|---|---|---|
| New 3DS (EE. UU.) | 11.17.0-50U | 13.3.3 | Nombres de carpetas en el menú HOME, pestaña Phone, pestaña de símbolos |
| 3DS antigua (Corea) | 11.16.0-42K | 13.5 | Con una versión algo anterior del teclado: nombres de carpetas, Configuración de la consola, Navegador de Internet, la aplicación de ajustes |

**No se ha probado nada más en una consola real.** Las demás regiones, modelos y versiones, como mucho, se han probado en un emulador o mediante simulación. Haz antes una copia de seguridad de la tarjeta SD y cuéntanos qué tal te ha ido abriendo una issue. La reparación automática añadida en la versión 1.1 solo se ha probado en un PC, no en una consola.
