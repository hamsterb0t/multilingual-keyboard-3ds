/* settings/source/ciahead.h with made-up server files; with arguments <folder> also the real tmd / cetk of the four fonts
 * (<TID>.tmd, <TID>.cetk; never part of this repository) */
#include <stdio.h>
#include <stdlib.h>
#include "ciahead.h"
static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL %d: %s\n", __LINE__, #c); } } while (0)
static size_t rd(const char *dir, uint64_t tid, const char *ext, uint8_t *b, size_t cap) {
    char p[300];
    snprintf(p, sizeof p, "%s/%016llX.%s", dir, (unsigned long long)tid, ext);
    FILE *f = fopen(p, "rb");
    size_t n = f ? fread(b, 1, cap, f) : 0;
    if (f) fclose(f);
    return n;
}
static void be(uint8_t *p, uint64_t v, int n) { while (n--) p[n] = (uint8_t)v, v >>= 8; }
int main(int argc, char **argv) {
    static uint8_t tmd[CH_TMD + CH_CERTS], tik[0x350 + CH_CERTS], out[CIA_HEAD], h[32], big[0x2000];
    static const uint8_t abc[4] = {0xba, 0x78, 0x16, 0xbf}, two[4] = {0x24, 0x8d, 0x6a, 0x61};
    ch_sha256((const uint8_t *)"abc", 3, h); CHECK(!memcmp(h, abc, 4));
    ch_sha256((const uint8_t *)"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56, h); CHECK(!memcmp(h, two, 4));
    /* LZ11: plain bytes, then a copy of 5 from 3 back; cut anywhere or pointing before the start = NULL */
    static const uint8_t lz[] = {0x11, 8, 0, 0, 0x10, 'a', 'b', 'c', 0x40, 0x02};
    size_t m = 0;
    uint8_t *u = ch_lz11(lz, sizeof lz, &m);
    CHECK(u && m == 8 && !memcmp(u, "abcabcab", 8));
    free(u);
    for (size_t i = 0; i < sizeof lz; i++) { uint8_t *c = malloc(i + 1); memcpy(c, lz, i); CHECK(!ch_lz11(c, i, &m)); free(c); }
    static const uint8_t far[] = {0x11, 8, 0, 0, 0x10, 'a', 'b', 'c', 0x40, 0x03};
    CHECK(!ch_lz11(far, sizeof far, &m) && !ch_lz11((const uint8_t *)"CFNT....", 8, &m));
    const FontTitle *t = &FONT_TITLE[2];
    uint32_t id = 0;
    for (size_t i = 0; i < sizeof tmd; i++) tmd[i] = (uint8_t)(i * 7);
    for (size_t i = 0; i < sizeof tik; i++) tik[i] = (uint8_t)(i * 5 + 1);
    be(tmd, 0x10004, 4), be(tik, 0x10004, 4), be(tmd + 0x18C, t->tid, 8), be(tik + 0x1DC, t->tid, 8), be(tmd + 0x1DC, t->version, 2), be(tmd + 0x1DE, 1, 2);
    be(tmd + 0xB04, 0x1A, 4), be(tmd + 0xB08, 0, 2), be(tmd + 0xB0C, t->size, 8);
#define GO(nt, nk) cia_head(out, tmd, nt, tik, nk, t, &id)
    CHECK(GO(sizeof tmd, sizeof tik) && id == 0x1A);
    CHECK(out[0] == 0x20 && out[1] == 0x20 && out[32] == 0x80 && out[33] == 0 && (out[24] | out[25] << 8 | out[26] << 16) == (int)t->size);
    CHECK(!memcmp(out + 0x2040, tik + 0x650, 0x400) && !memcmp(out + 0x2440, tik + 0x350, 0x300) && !memcmp(out + 0x2740, tmd + CH_TMD, 0x300));
    CHECK(!memcmp(out + 0x2A40, tik, 0x350) && !memcmp(out + 0x2DC0, tmd, CH_TMD));
    CHECK(!GO(sizeof tmd - 1, sizeof tik) && !GO(sizeof tmd, sizeof tik - 1) && !GO(0, 0));
    static const int at[] = {3, 0x193, 0x1DD, 0x1DF, 0xB09, 0xB13};   /* type, title, version, count, index, size */
    for (size_t i = 0; i < sizeof at / sizeof *at; i++) { tmd[at[i]] ^= 1; CHECK(!GO(sizeof tmd, sizeof tik)); tmd[at[i]] ^= 1; }
    tik[0x1E3] ^= 1; CHECK(!GO(sizeof tmd, sizeof tik)); tik[0x1E3] ^= 1;
    CHECK(GO(sizeof tmd, sizeof tik));
    for (int f = 0; argc > 1 && f < 4; f++) {
        size_t nt = rd(argv[1], FONT_TITLE[f].tid, "tmd", big, sizeof big), nk = rd(argv[1], FONT_TITLE[f].tid, "cetk", tik, sizeof tik);
        ch_sha256(big, nt, h);
        CHECK(!memcmp(h, FONT_TITLE[f].sha, 32) && cia_head(out, big, nt, tik, nk, &FONT_TITLE[f], &id));
    }
    printf("test_ciahead: %d/%d passed\n", total - fails, total);
    return fails != 0;
}
