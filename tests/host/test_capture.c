/* capture.h: the caller's bottom screen copied from the capture block into the fade texture */
#include "capture.h"
#include "check.h"
#include <stdlib.h>

/* independent reference: screen (x, y) -> framebuffer column x, row 239 - y, tiled as show_capture reads it */
static uint32_t ref_src(uint32_t x, uint32_t y) {
    uint32_t u = 239 - y, v = x;
    uint32_t m = (u & 1) | ((v & 1) << 1) | ((u & 2) << 1) | ((v & 2) << 2) | ((u & 4) << 2) | ((v & 4) << 3);
    return ((v >> 3) * 32 + (u >> 3)) * 64 + m;
}

int main(void) {
    /* tile_idx is a bijection on a 512x256 texture and stays inside it */
    static unsigned char seen[CAP_TEX_W * CAP_TEX_H];
    for (uint32_t y = 0; y < CAP_TEX_H; y++)
        for (uint32_t x = 0; x < CAP_TEX_W; x++) {
            uint32_t i = tile_idx(x, y, CAP_TEX_W);
            CHECK(i < CAP_TEX_W * CAP_TEX_H);
            if (i < CAP_TEX_W * CAP_TEX_H) { CHECK(!seen[i]); seen[i] = 1; }
        }
    {   /* cap_column_bgr8: one known colour per format, at its own place, the others stay black */
        static const struct { uint8_t px[4]; uint8_t bgr[3]; } C[5] = {
            {{0x00, 0x10, 0x20, 0x30}, {0x10, 0x20, 0x30}}, {{0x10, 0x20, 0x30}, {0x10, 0x20, 0x30}},
            {{0x1F, 0xF8}, {0xFF, 0x00, 0xFF}}, {{0xC0, 0x07}, {0x00, 0xFF, 0x00}}, {{0x50, 0xA1}, {0x55, 0x11, 0xAA}}};
        for (uint32_t fmt = 0; fmt <= 4; fmt++)
            for (int shift = 0; shift < 2; shift++) {
                uint32_t bpp = fmt == 0 ? 4 : fmt == 1 ? 3 : 2, x = 133, y = 57;
                uint8_t *src = calloc(CAP_BOT_BYTES(1), bpp), col[720];
                memcpy(src + ref_src(x, y) * bpp, C[fmt].px, bpp);
                cap_column_bgr8(src, col, fmt, x, shift);
                for (uint32_t k = 0; k < 720; k++)
                    CHECK(col[k] == (k / 3 == 239 - y ? C[fmt].bgr[k % 3] >> shift : 0));
                cap_column_bgr8(src, col, fmt, x + 1, shift);
                for (uint32_t k = 0; k < 720; k++) CHECK(!col[k]);
                free(src);
            }
    }
    for (uint32_t fmt = 0; fmt <= 4; fmt++) {
        uint32_t bpp = fmt == 0 ? 4 : fmt == 1 ? 3 : 2;
        uint8_t *src = malloc(CAP_BOT_BYTES(bpp)), *dst = calloc(CAP_TEX_W * CAP_TEX_H, bpp);
        /* each capture pixel holds a value derived from its screen position; alpha bits cleared */
        for (uint32_t y = 0; y < 240; y++)
            for (uint32_t x = 0; x < 320; x++) {
                uint8_t *p = src + ref_src(x, y) * bpp;
                CHECK(ref_src(x, y) * bpp + bpp <= CAP_BOT_BYTES(bpp));
                for (uint32_t b = 0; b < bpp; b++) p[b] = (uint8_t)(x * 7 + y * 13 + b * 31);
                if (fmt == 0) p[0] = 0;
                if (fmt == 3) p[0] &= 0xFE;
                if (fmt == 4) p[0] &= 0xF0;
            }
        CHECK(cap_bottom_to_tex(src, dst, fmt));
        int bad = 0;
        for (uint32_t y = 0; y < 240 && !bad; y++)
            for (uint32_t x = 0; x < 320 && !bad; x++) {
                const uint8_t *d = dst + tile_idx(x, y, CAP_TEX_W) * bpp;
                for (uint32_t b = 0; b < bpp; b++) {
                    uint8_t want = (uint8_t)(x * 7 + y * 13 + b * 31);
                    if (b == 0 && fmt == 0) want = 0xFF;
                    if (b == 0 && fmt == 3) want = (want & 0xFE) | 1;
                    if (b == 0 && fmt == 4) want = (want & 0xF0) | 0x0F;
                    if (d[b] != want) bad = 1;
                }
            }
        CHECK(!bad);
        free(src); free(dst);
    }
    CHECK(!cap_bottom_to_tex(NULL, NULL, 5));
    CHECK(fade_curve(-1) == 0 && fade_curve(0) == 0 && fade_curve(15) == 1 && fade_curve(16) == 1);
    for (int k = 1; k < FADE_FRAMES; k++) CHECK(fade_curve(k) > fade_curve(k - 1));
    CHECK_DONE("test_capture");
}
