/* Pictures of a system font -> 4-bit alpha for the glyph atlas (xfont.c). Nintendo's fonts are A4 with letters that fit an atlas
 * slot as they are. A font that somebody installed in place of one may have another format or larger letters: those are read too
 * and made smaller. Pure C, no libctru: tests/host runs it on a PC. */
#pragma once
#include <stdint.h>

/* bits per pixel: RGBA8 RGB8 RGBA5551 RGB565 RGBA4 LA8 HILO8 L8 A8 LA4 L4 A4 (GPU_TEXCOLOR 0..11; ETC1 has no letters) */
static const uint8_t XFP_BPP[12] = {32, 24, 16, 16, 16, 16, 16, 8, 8, 8, 4, 4};
#define XFP_CELL 64u   /* largest letter that is read */

/* place of a pixel in 8x8 tiles, w = width of the picture */
static inline uint32_t xfp_idx(uint32_t x, uint32_t y, uint32_t w) {
    uint32_t m = (x & 1) | (y & 1) << 1 | (x & 2) << 1 | (y & 2) << 2 | (x & 4) << 2 | (y & 4) << 3;
    return ((y >> 3) * (w >> 3) + (x >> 3)) * 64 + m;
}
/* pixel i of p as 0..15 */
static inline uint32_t xfp_get(const uint8_t *p, uint32_t fmt, uint32_t i) {
    if (fmt >= 10) return i & 1 ? p[i >> 1] >> 4 : p[i >> 1] & 15;   /* L4 A4 */
    p += i * (XFP_BPP[fmt] / 8);
    switch (fmt) {
    case 4: case 9: return p[0] & 15;          /* RGBA4 LA4: alpha is below */
    case 2: return p[0] & 1 ? 15 : 0;          /* RGBA5551 */
    case 3: return p[1] >> 4;                  /* RGB565: red */
    default: return p[0] >> 4;                 /* alpha is first, or there is only one value */
    }
}
/* size of a letter in the atlas: never more than max */
static inline uint32_t xfp_fit(uint32_t n, uint32_t max) { return n > max ? max : n; }
/* pixel (x, y) of a gw x gh letter at (gx, gy) of the picture, shown w x h large: the mean of 4 x 4 samples when it is smaller */
static inline uint32_t xfp_at(const uint8_t *p, uint32_t fmt, uint32_t sheetw, uint32_t gx, uint32_t gy, uint32_t gw, uint32_t gh,
                              uint32_t w, uint32_t h, uint32_t x, uint32_t y) {
    if (w == gw && h == gh) return xfp_get(p, fmt, xfp_idx(gx + x, gy + y, sheetw));
    uint32_t sum = 0;
    for (uint32_t j = 0; j < 4; j++)
        for (uint32_t i = 0; i < 4; i++)
            sum += xfp_get(p, fmt, xfp_idx(gx + (x * 8 + 2 * i + 1) * gw / (w * 8), gy + (y * 8 + 2 * j + 1) * gh / (h * 8), sheetw));
    return (sum + 8) / 16;
}
