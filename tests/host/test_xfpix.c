/* Reading letters out of font pictures (applet/source/xfpix.h): every format, and letters larger than an atlas slot. */
#include <stdlib.h>
#include <string.h>
#include "xfpix.h"
#include "check.h"

static void put(uint8_t *p, uint32_t fmt, uint32_t i, uint8_t v) {   /* v 0..15 as alpha, or as every channel */
    uint32_t n = XFP_BPP[fmt] / 8;
    if (fmt >= 10) { p[i >> 1] = (uint8_t)(i & 1 ? (p[i >> 1] & 15) | v << 4 : (p[i >> 1] & 0xF0) | v); return; }
    memset(p + i * n, 0x55, n);
    uint8_t *q = p + i * n;
    if (fmt == 4 || fmt == 9) q[0] = (uint8_t)(0x50 | v);
    else if (fmt == 2) q[0] = (uint8_t)(0x54 | (v > 7));
    else if (fmt == 3) q[1] = (uint8_t)(v << 4 | 5);
    else q[0] = (uint8_t)(v * 17);
}

int main(void) {
    enum { W = 64, H = 64 };
    for (uint32_t fmt = 0; fmt < 12; fmt++) {
        size_t n = W * H * XFP_BPP[fmt] / 8;
        uint8_t *p = malloc(n);   /* exact size: ASan sees a read past the end */
        for (uint32_t y = 0; y < H; y++) for (uint32_t x = 0; x < W; x++) put(p, fmt, xfp_idx(x, y, W), (uint8_t)((x * 3 + y * 5) & 15));
        int bad = 0;
        for (uint32_t y = 0; y < 31; y++) for (uint32_t x = 0; x < 25; x++) {   /* as it is */
            uint32_t want = ((x + 7) * 3 + (y + 9) * 5) & 15;
            if (fmt == 2) want = want > 7 ? 15 : 0;
            bad += xfp_at(p, fmt, W, 7, 9, 25, 31, 25, 31, x, y) != want;
        }
        CHECK(!bad);
        for (uint32_t y = 0; y < H; y++) for (uint32_t x = 0; x < W; x++) put(p, fmt, xfp_idx(x, y, W), y < H / 2 ? 15 : 0);
        CHECK(xfp_at(p, fmt, W, 0, 0, W, H, 25, 31, 0, 0) == 15 && xfp_at(p, fmt, W, 0, 0, W, H, 25, 31, 24, 14) == 15);   /* made smaller */
        CHECK(xfp_at(p, fmt, W, 0, 0, W, H, 25, 31, 0, 16) == 0 && xfp_at(p, fmt, W, 0, 0, W, H, 25, 31, 24, 30) == 0);
        uint32_t mid = xfp_at(p, fmt, W, 0, 0, W, H, 25, 31, 12, 15);
        CHECK(mid > 3 && mid < 12);
        free(p);
    }
    CHECK(xfp_fit(25, 25) == 25 && xfp_fit(26, 25) == 25 && xfp_fit(1, 25) == 1);
    CHECK_DONE("test_xfpix");
}
