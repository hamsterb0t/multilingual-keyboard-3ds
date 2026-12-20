/* Size checks of the SD font cache blocks (applet/source/xfcheck.h). */
#include "xfcheck.h"
#include "check.h"

int main(void) {
    /* range check: header copy starts at file offset 0 but blocks may not start before 8; table copy at base */
    CHECK(xfc_fits(8, 8, 8, 0, 16));
    CHECK(!xfc_fits(8, 9, 8, 0, 16));
    CHECK(!xfc_fits(4, 4, 8, 0, 16));
    CHECK(xfc_fits(16, 0, 8, 0, 16));
    CHECK(!xfc_fits(17, 0, 8, 0, 16));
    CHECK(xfc_fits(0x1000, 0x100, 0, 0x1000, 0x100));
    CHECK(!xfc_fits(0xFFF, 4, 0, 0x1000, 0x100));
    CHECK(!xfc_fits(0x10FF, 2, 0, 0x1000, 0x100));
    CHECK(!xfc_fits(0x1000, 0xFFFFFFFF, 0, 0x1000, 0x100));
    CHECK(!xfc_fits(0xFFFFFFFF, 1, 0, 0x1000, 0x100));
    CHECK(!xfc_fits(0x1001, 0xFFFFFFFF, 0, 0x1000, 0xFFFFFFFF));   /* no wrap-around */

    /* CWDH: 8-byte header + 3 bytes per glyph in [start, end] */
    CHECK(xfc_cwdh_bytes(0, 0) == 8 + 3);
    CHECK(xfc_cwdh_bytes(10, 19) == 8 + 30);
    CHECK(xfc_cwdh_bytes(0, 0xFFFF) == 8 + 3 * 0x10000u);
    CHECK(xfc_cwdh_bytes(5, 4) == 0);

    /* CMAP: 12-byte header + direct u16 / table u16 per code / scan count + 4 bytes per pair */
    CHECK(xfc_cmap_bytes(0x20, 0x7E, 0, 999) == 12 + 2);
    CHECK(xfc_cmap_bytes(0x20, 0x7E, 1, 999) == 12 + 2 * 95);
    CHECK(xfc_cmap_bytes(0, 0xFFFF, 1, 0) == 12 + 2 * 0x10000u);
    CHECK(xfc_cmap_bytes(0, 0xFFFF, 2, 0) == 12 + 2);
    CHECK(xfc_cmap_bytes(0, 0xFFFF, 2, 0xFFFF) == 12 + 2 + 4 * 0xFFFFu);
    CHECK(xfc_cmap_bytes(0x7E, 0x20, 0, 0) == 0);               /* end before begin */
    CHECK(xfc_cmap_bytes(0x7E, 0x20, 2, 1) == 0);
    CHECK(xfc_cmap_bytes(0, 1, 3, 0) == 0);                     /* unknown method */
    CHECK(xfc_cmap_bytes(0, 1, 0xFFFF, 0) == 0);

    /* a table CMAP whose entries run past the copy is caught by size + range together */
    uint32_t need = xfc_cmap_bytes(0x3000, 0x30FF, 1, 0);
    CHECK(xfc_fits(0x2000, need, 0, 0x2000, need));
    CHECK(!xfc_fits(0x2000, need, 0, 0x2000, need - 1));

    /* TGLP glyphs per sheet */
    CHECK(xfc_tglp_ok(1, 1));
    CHECK(!xfc_tglp_ok(0, 9));
    CHECK(!xfc_tglp_ok(9, 0));
    CHECK_DONE("test_xfcheck");
}
