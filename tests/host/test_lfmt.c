/* LZ11 / DARC / MSBT readers on synthetic files built here (no console data), plus a mutation run under ASan/UBSan. */
#include "lfmt.h"
#include "check.h"
#include <string.h>

typedef struct { uint8_t b[4096]; uint32_t n; } Buf;
static void put8(Buf *o, uint32_t v) { o->b[o->n++] = (uint8_t)v; }
static void put16(Buf *o, uint32_t v) { put8(o, v); put8(o, v >> 8); }
static void put32(Buf *o, uint32_t v) { put16(o, v); put16(o, v >> 16); }
static void set32(Buf *o, uint32_t at, uint32_t v) { for (int i = 0; i < 4; i++) o->b[at + i] = (uint8_t)(v >> 8 * i); }
static void align(Buf *o, uint32_t a, uint8_t fill) { while (o->n % a) put8(o, fill); }

/* ---- LZ11 ---- */
/* data = "ABCABCABCABC...": 3 literals then one back reference (disp 3) of the given length (short / 0x11.. / 0x111..) */
static void lz_build(Buf *o, uint32_t total, int ext_header) {
    o->n = 0;
    if (ext_header) { put32(o, 0x11); put32(o, total); }
    else put32(o, 0x11 | total << 8);
    uint32_t len = total - 3;
    put8(o, 0x10);                       /* flags: 3 literals, then a reference */
    put8(o, 'A'); put8(o, 'B'); put8(o, 'C');
    uint32_t disp = 3 - 1;
    if (len <= 0x10) { put8(o, (len - 1) << 4 | disp >> 8); put8(o, disp & 0xFF); }
    else if (len <= 0x110) { len -= 0x11; put8(o, len >> 4); put8(o, (len & 15) << 4 | disp >> 8); put8(o, disp & 0xFF); }
    else { len -= 0x111; put8(o, 0x10 | len >> 12); put8(o, (len >> 4) & 0xFF); put8(o, (len & 15) << 4 | disp >> 8); put8(o, disp & 0xFF); }
}
static int lz_ok(uint32_t total, int ext) {
    Buf in; uint32_t n = 0;
    lz_build(&in, total, ext);
    uint8_t *d = lf_lz11(in.b, in.n, 1u << 20, &n);
    int ok = d && n == total;
    for (uint32_t i = 0; ok && i < n; i++) ok = d[i] == "ABC"[i % 3];
    free(d);
    return ok;
}
static void test_lz11(void) {
    CHECK(lz_ok(10, 0));                 /* short reference */
    CHECK(lz_ok(3 + 0x11, 0));           /* 0x11.. form */
    CHECK(lz_ok(3 + 0x111, 0));          /* 0x111.. form */
    CHECK(lz_ok(3 + 0x2000, 1));         /* extended 32-bit size header */
    Buf in; uint32_t n;
    lz_build(&in, 10, 0);
    for (uint32_t cut = 0; cut < in.n; cut++) CHECK(lf_lz11(in.b, cut, 1u << 20, &n) == NULL);   /* every truncation */
    in.b[0] = 0x10;
    CHECK(lf_lz11(in.b, in.n, 1u << 20, &n) == NULL);                                         /* not LZ11 */
    lz_build(&in, 10, 0);
    CHECK(lf_lz11(in.b, in.n, 9, &n) == NULL);                                                 /* over the cap */
    /* reference before the start of the output */
    Buf bad = {{0}, 0};
    put32(&bad, 0x11 | 8 << 8); put8(&bad, 0x40); put8(&bad, 'A'); put8(&bad, 0x30); put8(&bad, 0x05);
    CHECK(lf_lz11(bad.b, bad.n, 1u << 20, &n) == NULL);
    bad.n = 0;
    put32(&bad, 0x11); put8(&bad, 0);                                                          /* ext header cut */
    CHECK(lf_lz11(bad.b, bad.n, 1u << 20, &n) == NULL);
}

/* ---- DARC: root + files, UTF-16 names, data after the table ---- */
static const char *DNAMES[] = {"a.bclyt", "tex.bclim", "x"};
static const char *DDATA[] = {"CLYT-data", "CLIM", "z"};
static void darc_build(Buf *o) {
    memset(o->b, 0, sizeof o->b);
    o->n = 0;
    put32(o, 0x63726164); put16(o, 0xFEFF); put16(o, 0x1C); put32(o, 0x01000000);
    put32(o, 0); put32(o, 0x1C); put32(o, 0); put32(o, 0);         /* size, table off, table len, data off: below */
    uint32_t n = 4, toff = 0x1C, names[4], nn = 0;
    Buf nb = {{0}, 0};
    names[0] = nn; put16(&nb, 0); nn = nb.n;                        /* root: empty name */
    for (int i = 0; i < 3; i++) {
        names[i + 1] = nn;
        for (const char *c = DNAMES[i]; *c; c++) put16(&nb, (uint8_t)*c);
        put16(&nb, 0);
        nn = nb.n;
    }
    put32(o, 0x01000000 | names[0]); put32(o, 0); put32(o, n);     /* root dir: entry count */
    uint32_t data0 = toff + n * 12 + nb.n;
    data0 = (data0 + 15) & ~15u;
    uint32_t doff = data0;
    for (int i = 0; i < 3; i++) {
        put32(o, names[i + 1]); put32(o, doff); put32(o, (uint32_t)strlen(DDATA[i]));
        doff += (uint32_t)strlen(DDATA[i]);
    }
    memcpy(o->b + o->n, nb.b, nb.n); o->n += nb.n;
    align(o, 16, 0);
    for (int i = 0; i < 3; i++) for (const char *c = DDATA[i]; *c; c++) put8(o, (uint8_t)*c);
    set32(o, 0xC, o->n); set32(o, 0x14, n * 12 + nb.n); set32(o, 0x18, data0);
}
static void test_darc(void) {
    Buf a; uint32_t sz = 0;
    darc_build(&a);
    for (int i = 0; i < 3; i++) {
        const uint8_t *d = lf_darc_get(a.b, a.n, DNAMES[i], &sz);
        CHECK(d && sz == strlen(DDATA[i]) && !memcmp(d, DDATA[i], sz));
    }
    CHECK(!lf_darc_get(a.b, a.n, "a.bcly", &sz));        /* prefix of a name */
    CHECK(!lf_darc_get(a.b, a.n, "a.bclyt2", &sz));      /* longer than a name */
    CHECK(!lf_darc_get(a.b, a.n, "", &sz) || sz == 0);
    Buf b = a;
    set32(&b, 0x1C + 2 * 12 + 4, 0xFFFFFFF0);            /* data offset out of range */
    CHECK(!lf_darc_get(b.b, b.n, "tex.bclim", &sz));
    b = a;
    set32(&b, 0x1C + 8, 0x40000000);                     /* entry count larger than the file */
    CHECK(!lf_darc_get(b.b, b.n, "x", &sz));
    b = a;
    set32(&b, 0x10, 0xFFFFFFFF);                         /* table offset out of range */
    CHECK(!lf_darc_get(b.b, b.n, "x", &sz));
    /* name running to the end of the buffer without a terminator */
    CHECK(!lf_darc_get(a.b, 0x1C + 4 * 12 + 3, "x", &sz));
    /* largest 24-bit name offset (0xFFFFFF): far past the file, skipped; the other entries still resolve */
    b = a;
    set32(&b, 0x1C + 3 * 12, 0x00FFFFFF);
    CHECK(!lf_darc_get(b.b, b.n, "x", &sz));
    CHECK(lf_darc_get(b.b, b.n, "tex.bclim", &sz) && sz == 4);
}

/* ---- MSBT: LBL1 (one group) + TXT2 ---- */
static const char *LABELS[] = {"btn_ok", "hint", "tagged"};
static const uint16_t S0[] = {'O', 'K', 0}, S1[] = {0xD55C, 0xAE00, 0}, S2[] = {'a', 0x0E, 1, 2, 0};
static const uint16_t *STRS[] = {S0, S1, S2};
static const uint32_t SLEN[] = {3, 3, 5};
static void msbt_build(Buf *o) {
    memset(o->b, 0, sizeof o->b);
    o->n = 0;
    for (const char *c = "MsgStdBn"; *c; c++) put8(o, (uint8_t)*c);
    put16(o, 0xFEFF); put16(o, 0); put8(o, 1); while (o->n < 0x20) put8(o, 0);   /* BOM FF FE, encoding 1 (UTF-16) */
    uint32_t h = o->n;                                    /* LBL1 */
    for (const char *c = "LBL1"; *c; c++) put8(o, (uint8_t)*c);
    put32(o, 0); put32(o, 0); put32(o, 0);
    uint32_t d0 = o->n;
    put32(o, 1); put32(o, 3); put32(o, 12);               /* 1 group: 3 labels at +12 */
    for (int i = 0; i < 3; i++) { put8(o, (uint8_t)strlen(LABELS[i])); for (const char *c = LABELS[i]; *c; c++) put8(o, (uint8_t)*c); put32(o, i); }
    set32(o, h + 4, o->n - d0);
    align(o, 16, 0xAB);
    h = o->n;                                             /* TXT2 */
    for (const char *c = "TXT2"; *c; c++) put8(o, (uint8_t)*c);
    put32(o, 0); put32(o, 0); put32(o, 0);
    d0 = o->n;
    put32(o, 3);
    uint32_t off = 4 + 3 * 4;
    for (int i = 0; i < 3; i++) { put32(o, off); off += SLEN[i] * 2; }
    for (int i = 0; i < 3; i++) for (uint32_t k = 0; k < SLEN[i]; k++) put16(o, STRS[i][k]);
    set32(o, h + 4, o->n - d0);
    align(o, 16, 0xAB);
}
static void test_msbt(void) {
    Buf m; uint32_t len = 99;
    msbt_build(&m);
    const uint16_t *s = lf_msbt_get(m.b, m.n, "btn_ok", &len);
    CHECK(s && len == 2 && s[0] == 'O' && s[1] == 'K');
    s = lf_msbt_get(m.b, m.n, "hint", &len);
    CHECK(s && len == 2 && s[0] == 0xD55C);
    s = lf_msbt_get(m.b, m.n, "tagged", &len);
    CHECK(s && len == 1);                                 /* stops at the control tag */
    CHECK(!lf_msbt_get(m.b, m.n, "btn", &len));
    CHECK(!lf_msbt_get(m.b, m.n, "missing", &len));
    Buf b = m;
    set32(&b, 0x24, 0x7FFFFFF0);                          /* LBL1 size past the end */
    CHECK(!lf_msbt_get(b.b, b.n, "btn_ok", &len));
    /* string index past the TXT2 table */
    b = m;
    for (uint32_t i = 0x30; i + 7 < b.n; i++) if (!memcmp(b.b + i + 1, "btn_ok", 6) && b.b[i] == 6) { set32(&b, i + 7, 77); break; }
    CHECK(!lf_msbt_get(b.b, b.n, "btn_ok", &len));
    /* TXT2 string offsets: odd, pointing inside the offset table, or at the end of the section */
    uint32_t t2 = 0;
    for (uint32_t i = 0x20; i + 4 <= m.n; i += 16) if (!memcmp(m.b + i, "TXT2", 4)) { t2 = i + 16; break; }
    CHECK(t2 != 0);
    uint32_t t2sz = m.b[t2 - 12] | m.b[t2 - 11] << 8;
    const uint32_t bad_off[] = {4 + 3 * 4 + 1, 4, 4 + 2 * 4, 0, t2sz, t2sz - 1};
    for (size_t i = 0; i < sizeof bad_off / sizeof *bad_off; i++) {
        b = m;
        set32(&b, t2 + 4, bad_off[i]);                    /* offset of string 0 ("btn_ok") */
        CHECK(!lf_msbt_get(b.b, b.n, "btn_ok", &len));
        CHECK(lf_msbt_get(b.b, b.n, "hint", &len) && len == 2);   /* the others are untouched */
    }
    /* header: big-endian BOM or a non-UTF-16 encoding byte */
    b = m; b.b[0x08] = 0xFE; b.b[0x09] = 0xFF;
    CHECK(!lf_msbt_get(b.b, b.n, "btn_ok", &len));
    for (uint8_t enc = 0; enc < 4; enc++) {
        if (enc == 1) continue;
        b = m; b.b[0x0C] = enc;                           /* 0 = UTF-8, 2 = UTF-32, 3 = unknown */
        CHECK(!lf_msbt_get(b.b, b.n, "btn_ok", &len));
    }
    /* every truncation of the file: never reads out of bounds (ASan), finds the label only when it is complete */
    for (uint32_t cut = 0; cut <= m.n; cut++) {
        uint8_t *c = malloc(cut ? cut : 1);
        memcpy(c, m.b, cut);
        s = lf_msbt_get(c, cut, "hint", &len);
        if (s) CHECK(len <= 2);
        free(c);
    }
}

/* ---- mutations: flip bytes of valid files and parse them from exact-size heap copies (ASan catches any overread) ---- */
static uint32_t rng = 12345;
static uint32_t rnd(void) { rng = rng * 1103515245 + 12345; return rng >> 8; }
static void mutate_run(const Buf *src, int kind) {
    for (int it = 0; it < 4000; it++) {
        uint8_t *c = malloc(src->n);
        memcpy(c, src->b, src->n);
        int flips = 1 + rnd() % 4;
        for (int k = 0; k < flips; k++) c[rnd() % src->n] = (uint8_t)rnd();
        uint32_t n = src->n - (rnd() % 4 == 0 ? rnd() % src->n : 0), sz, len;
        if (kind == 0) { uint8_t *d = lf_lz11(c, n, 1u << 16, &sz); free(d); }
        else if (kind == 1) { for (int i = 0; i < 3; i++) { const uint8_t *d = lf_darc_get(c, n, DNAMES[i], &sz); if (d) CHECK(d >= c && d + sz <= c + n); } }
        else for (int i = 0; i < 3; i++) { const uint16_t *s = lf_msbt_get(c, n, LABELS[i], &len); if (s) CHECK((const uint8_t *)(s + len) <= c + n); }
        free(c);
    }
}

int main(void) {
    test_lz11();
    test_darc();
    test_msbt();
    Buf b;
    lz_build(&b, 3 + 0x111, 0); mutate_run(&b, 0);
    darc_build(&b); mutate_run(&b, 1);
    msbt_build(&b); mutate_run(&b, 2);
    CHECK_DONE("test_lfmt");
}
