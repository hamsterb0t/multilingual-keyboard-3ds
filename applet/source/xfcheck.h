/* Size checks for the CWDH / CMAP / TGLP blocks of the SD-card font cache (xfont.c). Pure C on field values, no libctru,
 * so tests/host can run them on a PC. Sizes follow the 3DS file layout (32-bit `next` pointers); xfont.c asserts that
 * libctru's structs (CWDH_s, CMAP_s, charWidthInfo_s) match it.
 * What libctru reads from a block, and so what must lie inside our copy of the file:
 *   fontGetCharWidthInfo:        CWDH widths[g - startIndex] for startIndex <= g <= endIndex (3 bytes each)
 *   fontGlyphIndexFromCodePoint: CMAP direct: indexOffset (2 bytes); table: indexTable[cp - codeBegin] (2 bytes each);
 *                                any other method is scanned: nScanEntries (2 bytes) + that many {code, glyph} (4 bytes)
 *   fontCalcGlyphPos:            divides by TGLP nRows * nLines */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define XFC_CWDH_HDR  8u    /* startIndex, endIndex, next */
#define XFC_CWDH_ITEM 3u    /* charWidthInfo_s: left, glyphWidth, charWidth */
#define XFC_CMAP_HDR  12u   /* codeBegin, codeEnd, mappingMethod, reserved, next */

/* [off, off + need) lies in the copy [base, base + len) of the file, and off >= min_off (overflow-safe) */
static inline bool xfc_fits(uint32_t off, uint32_t need, uint32_t min_off, uint32_t base, uint32_t len) {
    return off >= min_off && off >= base && off - base <= len && need <= len - (off - base);
}

/* bytes a CWDH block covers (header + widths), 0 when endIndex < startIndex */
static inline uint32_t xfc_cwdh_bytes(uint16_t start, uint16_t end) {
    return end < start ? 0 : XFC_CWDH_HDR + XFC_CWDH_ITEM * ((uint32_t)end - start + 1);
}

/* bytes a CMAP block covers (header + mapping data), 0 when invalid: codeEnd < codeBegin or an unknown method
 * (libctru would treat it as a scan). n_scan (the u16 after the header) only counts for the scan method. */
static inline uint32_t xfc_cmap_bytes(uint16_t begin, uint16_t end, uint16_t method, uint16_t n_scan) {
    if (end < begin) return 0;
    switch (method) {
    case 0: return XFC_CMAP_HDR + 2;                                    /* direct: indexOffset */
    case 1: return XFC_CMAP_HDR + 2 * ((uint32_t)end - begin + 1);      /* table: one u16 per code */
    case 2: return XFC_CMAP_HDR + 2 + 4 * (uint32_t)n_scan;             /* scan: count + {code, glyph} */
    default: return 0;
    }
}

/* TGLP glyphs per row / rows per sheet: both non-zero (fontCalcGlyphPos divides by their product) */
static inline bool xfc_tglp_ok(uint16_t n_rows, uint16_t n_lines) { return n_rows && n_lines; }
