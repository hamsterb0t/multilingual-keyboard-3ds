# Third-party software and data

## Libraries

| Name | Used for | License |
|---|---|---|
| [libctru](https://github.com/devkitPro/libctru) | access to the 3DS system | zlib |
| [citro3d](https://github.com/devkitPro/citro3d) | drawing | zlib |
| [citro2d](https://github.com/devkitPro/citro2d) | drawing | zlib |
| newlib and the GCC runtime (from [devkitARM](https://devkitpro.org/)) | C library | several permissive licenses; GPL with the GCC Runtime Library Exception |

Their source code is not part of this repository. They are linked into the finished programs.

libctru, citro3d and citro2d:

> This software is provided 'as-is', without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of this software.
>
> Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to the following restrictions:
>
> 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
> 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
> 3. This notice may not be removed or altered from any source distribution.

## Dictionaries

The release zip contains conversion dictionaries made from Mozc/IPAdic, CC-CEDICT, jieba and Unihan data. They are separate files in `3ds/ukbd/dict`, under their own licenses, with the notices beside them. Details: `ime/DICTIONARIES.md` in the source code, `README.md` in the dictionary folder of the zip.
