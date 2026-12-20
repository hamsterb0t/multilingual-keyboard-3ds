#pragma once
/* Caller's screen in the APT capture block -> GPU texture (pure, checked by tests/host/test_capture.c).
 * The caller copies each screen as a GPU tiled image: 8x8 Morton tiles, 256 px per framebuffer column
 * (framebuffer column = screen x, row = 239 - screen y). */
#include <stdint.h>
#include <string.h>

/* Stock ApltFade SceneIn / SceneOut: frames 0..15, one curve for the position, the alpha and the mask. Hermite keys at
 * frames 0 and 15, start slope 1/15 per frame, end slope 0: it starts at full speed and slows down at the end (checked
 * against the console's own animation by tests/host/test_stock.c). Returns how far frame k is: 0 at 0, 1 from 15 on. */
#define FADE_FRAMES 16
static inline float fade_curve(int k) {
    float t = k / (FADE_FRAMES - 1.0f);
    return k <= 0 ? 0.0f : k >= FADE_FRAMES - 1 ? 1.0f : t + t * t - t * t * t;
}

static inline uint32_t tile_idx(uint32_t x, uint32_t y, uint32_t w) {
    uint32_t m = (x & 1) | (y & 1) << 1 | (x & 2) << 1 | (y & 2) << 2 | (x & 4) << 2 | (y & 4) << 3;
    return ((y >> 3) * (w >> 3) + (x >> 3)) * 64 + m;
}

#define CAP_BOT_BYTES(bpp) (256u * 320u * (bpp))   /* bytes of the bottom screen in the capture block */
#define CAP_TEX_W 512u
#define CAP_TEX_H 256u

/* bottom screen (320x240) -> CAP_TEX_W x CAP_TEX_H texture, texture row 0 = top of the screen (as the xfont atlas).
 * fmt = GSP framebuffer format (0 RGBA8, 1 BGR8, 2 RGB565, 3 RGB5A1, 4 RGBA4), bytes as the matching GPU texture
 * format; the screen's own alpha is meaningless, so it is made opaque. Returns false for an unknown format. */
static inline int cap_bottom_to_tex(const uint8_t *src, uint8_t *dst, uint32_t fmt) {
    if (fmt > 4) return 0;
    uint32_t bpp = fmt == 0 ? 4 : fmt == 1 ? 3 : 2;
    for (uint32_t y = 0; y < 240; y++)
        for (uint32_t x = 0; x < 320; x++) {
            uint8_t *d = dst + tile_idx(x, y, CAP_TEX_W) * bpp;
            memcpy(d, src + tile_idx(239 - y, x, 256) * bpp, bpp);
            if (fmt == 0) d[0] = 0xFF;            /* RGBA8: bytes A B G R */
            else if (fmt == 3) d[0] |= 0x01;      /* RGB5A1: alpha = bit 0 */
            else if (fmt == 4) d[0] |= 0x0F;      /* RGBA4: alpha = low nibble */
        }
    return 1;
}

/* column x of a captured screen -> the 240 pixels of that column of a BGR8 framebuffer, each halved shift times */
static inline void cap_column_bgr8(const uint8_t *src, uint8_t *dst, uint32_t fmt, uint32_t x, int shift) {
    uint32_t bpp = fmt == 0 ? 4 : fmt == 1 ? 3 : 2;
    for (uint32_t y = 0; y < 240; y++, dst += 3) {
        const uint8_t *s = src + tile_idx(y, x, 256) * bpp;
        uint32_t r, g, b, v = s[0] | (uint32_t)s[1] << 8;
        if (fmt == 0) { b = s[1]; g = s[2]; r = s[3]; }
        else if (fmt == 1) { b = s[0]; g = s[1]; r = s[2]; }
        else if (fmt == 4) { r = (v >> 12) * 17; g = (v >> 8 & 15) * 17; b = (v >> 4 & 15) * 17; }
        else {
            r = v >> 11; r = r << 3 | r >> 2;
            if (fmt == 2) { g = v >> 5 & 63; g = g << 2 | g >> 4; b = v & 31; }
            else { g = v >> 6 & 31; g = g << 3 | g >> 2; b = v >> 1 & 31; }
            b = b << 3 | b >> 2;
        }
        dst[0] = b >> shift; dst[1] = g >> shift; dst[2] = r >> shift;
    }
}
