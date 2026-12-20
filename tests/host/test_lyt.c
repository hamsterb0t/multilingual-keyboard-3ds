/* BCLYT / BCLAN runtime (applet/source/lyt.c) on synthetic files built here from the structures lyt.c reads
 * (no console data): known-good layouts and animations load with the expected panes, materials and curve values,
 * then every truncation, targeted bad offsets / counts, and a fixed-seed mutation run under ASan / UBSan.
 * GPU calls go to the no-op stubs in stub3ds/. */
#include "lyt.h"
#include "check.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

/* ---------------- byte builder ---------------- */
typedef struct { uint8_t b[8192]; uint32_t n; } Buf;
static void put8(Buf *o, uint32_t v) { if (o->n < sizeof o->b) o->b[o->n] = (uint8_t)v; o->n++; }
static void put16(Buf *o, uint32_t v) { put8(o, v); put8(o, v >> 8); }
static void put32(Buf *o, uint32_t v) { put16(o, v); put16(o, v >> 16); }
static void putf(Buf *o, float f) { uint32_t v; memcpy(&v, &f, 4); put32(o, v); }
static void putz(Buf *o, uint32_t n) { while (n--) put8(o, 0); }
static void putname(Buf *o, const char *s, uint32_t n) { for (uint32_t i = 0; i < n; i++) put8(o, i < strlen(s) ? (uint8_t)s[i] : 0); }
static void set16(Buf *o, uint32_t at, uint32_t v) { o->b[at] = (uint8_t)v; o->b[at + 1] = (uint8_t)(v >> 8); }
static void set32(Buf *o, uint32_t at, uint32_t v) { for (int i = 0; i < 4; i++) o->b[at + i] = (uint8_t)(v >> 8 * i); }
static void setf(Buf *o, uint32_t at, float f) { uint32_t v; memcpy(&v, &f, 4); set32(o, at, v); }
static void align(Buf *o, uint32_t a) { while (o->n % a) put8(o, 0); }
static uint32_t rd32b(const Buf *o, uint32_t at) { return o->b[at] | o->b[at + 1] << 8 | o->b[at + 2] << 16 | (uint32_t)o->b[at + 3] << 24; }

/* section start / end (fills in the size) */
static uint32_t sec_begin(Buf *o, const char *magic) { uint32_t at = o->n; putname(o, magic, 4); put32(o, 0); return at; }
static void sec_end(Buf *o, uint32_t at) { align(o, 4); set32(o, at + 4, o->n - at); }

/* ---------------- DARC holding named files (same shape lf_darc_get reads) ---------------- */
typedef struct { const char *name; const uint8_t *data; uint32_t size; } DFile;
static uint8_t *darc_make(const DFile *f, int nf, uint32_t *outsz) {
    static Buf o;
    memset(&o, 0, sizeof o);
    put32(&o, 0x63726164); put16(&o, 0xFEFF); put16(&o, 0x1C); put32(&o, 0x01000000);
    put32(&o, 0); put32(&o, 0x1C); put32(&o, 0); put32(&o, 0);
    uint32_t n = (uint32_t)nf + 1, toff = 0x1C, names[16];
    Buf nb; nb.n = 0;
    put16(&nb, 0);
    for (int i = 0; i < nf; i++) {
        names[i] = nb.n;
        for (const char *c = f[i].name; *c; c++) put16(&nb, (uint8_t)*c);
        put16(&nb, 0);
    }
    put32(&o, 0x01000000); put32(&o, 0); put32(&o, n);
    uint32_t doff = (toff + n * 12 + nb.n + 15) & ~15u;
    for (int i = 0; i < nf; i++) {
        put32(&o, names[i]); put32(&o, doff); put32(&o, f[i].size);
        doff = (doff + f[i].size + 15) & ~15u;
    }
    memcpy(o.b + o.n, nb.b, nb.n); o.n += nb.n;
    uint32_t total = doff;
    uint8_t *r = calloc(1, total);
    memcpy(r, o.b, o.n);
    doff = (toff + n * 12 + nb.n + 15) & ~15u;
    for (int i = 0; i < nf; i++) { memcpy(r + doff, f[i].data, f[i].size); doff = (doff + f[i].size + 15) & ~15u; }
    r[0xC] = (uint8_t)total; r[0xD] = (uint8_t)(total >> 8); r[0xE] = (uint8_t)(total >> 16);
    *outsz = total;
    return r;
}

/* 8x8 RGBA8 texture: image data then the 0x28-byte CLIM footer (magic, width/height at +0x1C, format at +0x20) */
static Buf clim;
static void clim_build(void) {
    memset(&clim, 0, sizeof clim);
    for (int i = 0; i < 8 * 8 * 4; i++) put8(&clim, i);
    uint32_t f = clim.n;
    putz(&clim, 0x28);
    memcpy(clim.b + f, "CLIM", 4);
    set16(&clim, f + 0x1C, 8); set16(&clim, f + 0x1E, 8); set32(&clim, f + 0x20, 9);
}

/* ---------------- CLYT ---------------- */
/* common pane header: flags, origin, alpha, name, translate, scale, size */
static void pane_head(Buf *o, uint8_t flags, uint8_t origin, uint8_t alpha, const char *name, float tx, float ty, float sx,
                      float sy, float w, float h) {
    put8(o, flags); put8(o, origin); put8(o, alpha); put8(o, 0);
    putname(o, name, 16);
    putz(o, 8);                                        /* user data */
    putf(o, tx); putf(o, ty); putf(o, 0);              /* 0x24 translate */
    putz(o, 12);                                       /* 0x30 rotate */
    putf(o, sx); putf(o, sy);                          /* 0x3C scale */
    putf(o, w); putf(o, h);                            /* 0x44 size */
}
static uint32_t TXT_OFF, WND_OFF, PIC_OFF, NSEC_LYT;  /* section offsets for targeted corruption */
static Buf lyt;
static void lyt_build(void) {
    Buf *o = &lyt;
    memset(o, 0, sizeof *o);
    put32(o, 0x54594C43); put16(o, 0xFEFF); put16(o, 0x14); put32(o, 0x02020000); put32(o, 0); put16(o, 0); put16(o, 0);
    int ns = 0;
    uint32_t s;
    s = sec_begin(o, "lyt1"); put8(o, 1); putz(o, 3); putf(o, 320); putf(o, 240); sec_end(o, s); ns++;
    s = sec_begin(o, "txl1"); put16(o, 2); put16(o, 0); put32(o, 8); put32(o, 16);   /* name offsets from 0xC */
    putname(o, "t.bclim", 8); putname(o, "missing", 8); sec_end(o, s); ns++;
    /* mat1: mat_a = texture 0 (wrap repeat / mirror) + one SRT; mat_b = colours only; offsets from section start */
    s = sec_begin(o, "mat1"); put16(o, 2); put16(o, 0);
    uint32_t mt = o->n; put32(o, 0); put32(o, 0);
    set32(o, mt, o->n - s);
    putname(o, "mat_a", 20); put32(o, 0x04030201); put32(o, 0xF8F9FAFB); putz(o, 0x30 - 0x1C); put32(o, 1 | 1 << 2);
    put16(o, 0); put8(o, 2); put8(o, 3);
    putf(o, 0.25f); putf(o, -0.5f); putf(o, 0); putf(o, 2); putf(o, 3);
    set32(o, mt + 4, o->n - s);
    putname(o, "mat_b", 20); put32(o, 0x00000000); put32(o, 0xFF102030); putz(o, 0x30 - 0x1C); put32(o, 0);
    sec_end(o, s); ns++;
    s = sec_begin(o, "pan1"); pane_head(o, 1 | 2, 4, 200, "RootPane", 10, 20, 2, 2, 320, 240); sec_end(o, s); ns++;
    s = sec_begin(o, "pas1"); sec_end(o, s); ns++;
    PIC_OFF = s = sec_begin(o, "pic1"); pane_head(o, 1, 0, 255, "P_pic", 5, -5, 1, 1, 40, 30);
    for (int k = 0; k < 16; k++) put8(o, 0x10 + k);
    put16(o, 0); put8(o, 1); put8(o, 0);
    for (int k = 0; k < 8; k++) putf(o, k * 0.125f);
    sec_end(o, s); ns++;
    s = sec_begin(o, "pic1"); pane_head(o, 1, 0, 255, "P_pi2", 0, 0, 1, 1, 8, 8);
    putz(o, 16); put16(o, 1); put8(o, 0); put8(o, 0); sec_end(o, s); ns++;
    TXT_OFF = s = sec_begin(o, "txt1"); pane_head(o, 1, 4, 255, "T_txt", 0, 40, 1, 1, 100, 20);
    put16(o, 6); put16(o, 4); put16(o, 1); put16(o, 0);                       /* 0x4C buf/str len, 0x50 material */
    put8(o, 4); putz(o, 3); put32(o, 0x6C + 4);                                 /* 0x54 text pos, 0x58 text offset */
    put32(o, 0xFF80FF80); put32(o, 0xFFFFFFFF); putf(o, 12); putf(o, 14);       /* 0x5C colours, 0x64 font size */
    putz(o, 4);
    put16(o, 'H'); put16(o, 'i'); put16(o, 0); sec_end(o, s); ns++;
    WND_OFF = s = sec_begin(o, "wnd1"); pane_head(o, 1, 0, 255, "W_wnd", 0, 0, 1, 1, 64, 32);
    putz(o, 16); put8(o, 1); putz(o, 3); put32(o, 0x68); put32(o, 0x68 + 52);  /* 0x4C insets, 0x5C frames, 0x60 / 0x64 */
    for (int k = 0; k < 16; k++) put8(o, 0x80 + k);
    put16(o, 1); put8(o, 1); put8(o, 0);
    for (int k = 0; k < 8; k++) putf(o, (float)k);
    put32(o, 0x68 + 52 + 4); put16(o, 0); put8(o, 1); put8(o, 0);
    sec_end(o, s); ns++;
    s = sec_begin(o, "bnd1"); pane_head(o, 1, 4, 255, "B_btn", 0, -40, 1, 1, 50, 20); sec_end(o, s); ns++;
    s = sec_begin(o, "pae1"); sec_end(o, s); ns++;
    s = sec_begin(o, "grp1"); putname(o, "RootGroup", 16); put32(o, 0); sec_end(o, s); ns++;
    NSEC_LYT = (uint32_t)ns;
    set32(o, 0xC, o->n); set16(o, 0x10, ns);
}

/* ---------------- CLAN ---------------- */
typedef struct { uint8_t idx, tg, type; int n; float k[4][3]; } Info;
typedef struct { const char *magic; int ninfo; Info info[3]; } Tag;
typedef struct { const char *name; uint8_t ismat; int ntag; Tag tag[3]; } Ent;
static uint32_t PAI_OFF;
static Buf lan;
static void lan_build(const Ent *E, int ne) {
    Buf *o = &lan;
    memset(o, 0, sizeof *o);
    put32(o, 0x4E414C43); put16(o, 0xFEFF); put16(o, 0x14); put32(o, 0x02020000); put32(o, 0); put16(o, 2); put16(o, 0);
    uint32_t s = sec_begin(o, "pat1"); putz(o, 0x10); sec_end(o, s);
    PAI_OFF = s = sec_begin(o, "pai1");
    put16(o, 10); put8(o, 0); put8(o, 0); put16(o, 1); put16(o, (uint32_t)ne); put32(o, 0);   /* 0x10 entry table */
    put32(o, 4); putname(o, "t.bclim", 8);                                     /* texture names, offsets from 0x14 */
    align(o, 4);
    set32(o, s + 0x10, o->n - s);
    uint32_t et = o->n;
    putz(o, 4 * (uint32_t)ne);
    for (int e = 0; e < ne; e++) {
        uint32_t eo = o->n;
        set32(o, et + 4 * e, eo - s);
        putname(o, E[e].name, 20); put8(o, (uint32_t)E[e].ntag); put8(o, E[e].ismat); putz(o, 2);
        uint32_t tt = o->n;
        putz(o, 4 * (uint32_t)E[e].ntag);
        for (int t = 0; t < E[e].ntag; t++) {
            const Tag *T = &E[e].tag[t];
            uint32_t to = o->n;
            set32(o, tt + 4 * t, to - eo);
            putname(o, T->magic, 4); put8(o, (uint32_t)T->ninfo); putz(o, 3);
            uint32_t it = o->n;
            putz(o, 4 * (uint32_t)T->ninfo);
            for (int i = 0; i < T->ninfo; i++) {
                const Info *I = &T->info[i];
                uint32_t io = o->n;
                set32(o, it + 4 * i, io - to);
                put8(o, I->idx); put8(o, I->tg); put8(o, I->type); put8(o, 0); put16(o, (uint32_t)I->n); put16(o, 0);
                put32(o, 12);
                for (int k = 0; k < I->n; k++) {
                    putf(o, I->k[k][0]);
                    if (I->type == 2) { putf(o, I->k[k][1]); putf(o, I->k[k][2]); }
                    else { put16(o, (uint32_t)I->k[k][1]); put16(o, 0); }
                }
            }
        }
    }
    sec_end(o, s);
    set32(o, 0xC, o->n);
}
static const Ent ENTS[] = {
    {"P_pic", 0, 3, {{"CLPA", 2, {{0, 0, 2, 2, {{0, 0, 20}, {10, 100, 0}}}, {0, 7, 2, 1, {{0, 3, 0}}}}},
                     {"CLVI", 1, {{0, 0, 1, 2, {{0, 1}, {5, 0}}}}},
                     {"CLVC", 2, {{0, 16, 2, 2, {{0, 0, 0}, {4, 300, 0}}}, {0, 5, 1, 1, {{0, 77}}}}}}},
    {"mat_a", 1, 3, {{"CLMC", 1, {{0, 4, 1, 2, {{0, 7}, {3, 9}}}}},
                     {"CLTP", 1, {{0, 0, 1, 1, {{0, 0}}}}},
                     {"CLTS", 1, {{0, 3, 2, 2, {{0, 1, 0}, {8, 5, 0}}}}}}},
    {"W_wnd", 0, 1, {{"CLPA", 1, {{0, 9, 2, 1, {{0, 77, 0}}}}}}},
};
#define NENTS (int)(sizeof ENTS / sizeof ENTS[0])

/* ---------------- loading from an archive ---------------- */
typedef struct { LArc a; Layout L; LAnim A; bool lok, aok; } Pair;
static void pair_open(Pair *p, const uint8_t *ly, uint32_t lysz, const uint8_t *an, uint32_t ansz) {
    DFile f[3] = {{"x.bclyt", ly, lysz}, {"x.bclan", an, ansz}, {"t.bclim", clim.b, clim.n}};
    p->a.buf = darc_make(f, 3, &p->a.size);
    p->lok = lyt_load(&p->L, &p->a, "x.bclyt");
    p->aok = lanim_load(&p->A, &p->a, "x.bclan");
}
static void pair_close(Pair *p) {
    lyt_free(&p->L);
    lanim_free(&p->A);
    larc_close(&p->a);
    lyt_tex_free_all();
}

/* text callback: reads every unit (ASan checks the pointer / length lyt.c hands out) */
static unsigned text_sum;
static float text_cb(float x, float y, float sx, float sy, const u16 *s, size_t n, u32 abgr, bool measure) {
    (void)x; (void)y; (void)sx; (void)sy; (void)abgr; (void)measure;
    for (size_t i = 0; i < n; i++) text_sum += s[i];
    return (float)n;
}

static bool feq(float a, float b) { return fabsf(a - b) < 1e-3f; }

/* every public entry point on one (possibly hostile) pair */
static int n_cases;
static void exercise(Pair *p) {
    n_cases++;
    Layout *L = &p->L;
    static const float FR[] = {-1, 0, 2.5f, 5, 1e9f};
    for (unsigned i = 0; i < sizeof FR / sizeof FR[0]; i++) {
        lyt_reset(L);
        lyt_anim(L, &p->A, -1, FR[i]);
        lyt_anim(L, &p->A, L->npanes ? L->npanes - 1 : -1, FR[i]);
        lyt_anim_as(L, &p->A, -1, FR[i], "c", "2");
        lyt_anim_as(L, &p->A, -1, FR[i], "x", "toolongreplacementname");
        lyt_draw(L, text_cb);
        lyt_draw(L, NULL);
    }
    char names[8][21];
    int n = lanim_list(&p->A, names, 8);
    CHECK(n >= 0 && n <= 8);
    for (int i = 0; i < n; i++) CHECK(memchr(names[i], 0, 21));
    for (int i = 0; i < L->npanes; i++) {
        CHECK(L->panes[i].parent < i);                 /* lyt_update relies on parents coming first */
        CHECK(L->panes[i].mat < L->nmats && L->panes[i].cmat < L->nmats);
        for (int k = 0; k < 4; k++) CHECK(L->panes[i].fmat[k] < L->nmats);
        CHECK(L->panes[i].nframes <= 4 && L->panes[i].origin < 9);
        float x0, y0, x1, y1;
        lyt_rect(L, i, &x0, &y0, &x1, &y1);
    }
    for (int i = 0; i < L->nmats; i++) CHECK(L->mats[i].tex >= -1 && L->mats[i].tex < 160);
    lyt_hit(L, "B_", 160, 120);
    lyt_hit(L, "", 0, 0);
    static const u16 over[] = {'o', 'k'};
    lyt_set_text(L, "T_txt", over, 2);
    lyt_set_vis(L, "T_txt", 1);
    lyt_draw(L, text_cb);
    lyt_set_text(L, "T_txt", NULL, 0);
    lyt_set_vis(L, "T_txt", -1);
}

/* ---------------- known-good files ---------------- */
static void test_valid(void) {
    Pair p;
    pair_open(&p, lyt.b, lyt.n, lan.b, lan.n);
    CHECK(p.lok && p.aok);
    Layout *L = &p.L;
    CHECK(L->npanes == 6 && L->nmats == 2);
    int root = lyt_find(L, "RootPane"), pic = lyt_find(L, "P_pic"), pi2 = lyt_find(L, "P_pi2"), txt = lyt_find(L, "T_txt"),
        wnd = lyt_find(L, "W_wnd"), bnd = lyt_find(L, "B_btn");
    CHECK(root == 0 && pic == 1 && pi2 == 2 && txt == 3 && wnd == 4 && bnd == 5);
    CHECK(lyt_find(L, "RootGroup") == -1 && lyt_find(L, "nope") == -1);
    /* pas1 after RootPane: everything up to pae1 is its child; grp1 is not a pane */
    CHECK(L->panes[root].parent == -1);
    for (int i = 1; i <= 5; i++) CHECK(L->panes[i].parent == root);
    /* materials */
    LMat *A = &L->mats[0], *B = &L->mats[1];
    CHECK(!strcmp(A->name, "mat_a") && !strcmp(B->name, "mat_b"));
    CHECK(A->black[0] == 1 && A->black[3] == 4 && A->white[0] == 0xFB);
    CHECK(A->tex >= 0 && A->wrap_s == 2 && A->wrap_t == 3);
    CHECK(feq(A->tsrt[0], 0.25f) && feq(A->tsrt[1], -0.5f) && feq(A->tsrt[3], 2) && feq(A->tsrt[4], 3));
    CHECK(B->tex == -1 && feq(B->tsrt[3], 1) && B->white[3] == 0xFF);
    /* panes */
    LPane *P = &L->panes[pic];
    CHECK(P->type == LP_PIC && P->mat == 0 && P->vc[0][0] == 0x10 && P->vc[3][3] == 0x1F && feq(P->uv[7], 0.875f));
    CHECK(feq(P->tx, 5) && feq(P->ty, -5) && feq(P->w, 40) && feq(P->h, 30));
    CHECK(L->panes[pi2].mat == 1 && feq(L->panes[pi2].uv[2], 1) && feq(L->panes[pi2].uv[7], 1));
    P = &L->panes[txt];
    CHECK(P->type == LP_TXT && P->mat == 1 && P->tpos == 4 && P->text_len == 2 && P->text[0] == 'H' && P->text[1] == 'i');
    CHECK(feq(P->fw, 12) && feq(P->fh, 14) && P->fcol[0][0] == 0x80);
    P = &L->panes[wnd];
    CHECK(P->type == LP_WND && P->cmat == 1 && P->cvc[0][0] == 0x80 && feq(P->cuv[7], 7) && P->nframes == 1 && P->fmat[0] == 0 &&
          P->fflip[0] == 1);
    CHECK(L->panes[bnd].type == LP_BND);
    /* transforms: RootPane origin 4 (centre), alpha propagated (flag 2) */
    lyt_update(L);
    CHECK(feq(L->gx[pic], 10 + 2 * 5) && feq(L->gy[pic], 20 + 2 * -5) && feq(L->gsx[pic], 2));
    CHECK(feq(L->ga[pic], 200 / 255.0f));
    float x0, y0, x1, y1;
    lyt_rect(L, bnd, &x0, &y0, &x1, &y1);     /* centre (10, 20 - 80) * 2 scale, 100 x 40 */
    CHECK(feq(x0, 160 + 10 - 50) && feq(x1, 160 + 10 + 50) && feq(y0, 120 - (20 - 80) - 20) && feq(y1, 120 - (20 - 80) + 20));
    CHECK(lyt_hit(L, "B_", 170, 180) == bnd && lyt_hit(L, "B_", 0, 0) == -1 && lyt_hit(L, "C_", 170, 180) == -1);

    /* animation curves */
    char names[8][21];
    CHECK(lanim_list(&p.A, names, 8) == NENTS && !strcmp(names[0], "P_pic") && !strcmp(names[1], "mat_a"));
    CHECK(lanim_list(&p.A, names, 1) == 1);
    CHECK(p.A.ntex == 1 && p.A.tex[0] == A->tex);
    lyt_anim(L, &p.A, -1, 5);               /* hermite 0 -> 100 over 0..10, slope 20 then 0: 50 + 0.125*20*10 = 75 */
    P = &L->panes[pic];
    CHECK(feq(P->tx, 75) && feq(P->sy, 3) && P->vis == 0);
    CHECK(P->alpha == 255);                 /* 300 clamped */
    CHECK(P->vc[1][1] == 77);              /* step colour */
    CHECK(L->mats[0].white[0] == 9 && L->mats[0].tex == A->tex);
    CHECK(feq(L->mats[0].tsrt[3], 1 * 0.31640625f + 5 * 0.68359375f));   /* CLTS hermite 1 -> 5 over 0..8, t = .625 */
    CHECK(feq(L->panes[wnd].h, 77) && feq(L->panes[wnd].w, 64));
    lyt_reset(L);
    CHECK(feq(L->panes[pic].tx, 5) && L->panes[pic].vis == 1 && L->mats[0].white[0] == 0xFB);
    lyt_anim(L, &p.A, -1, 2.5f);            /* t = 0.25: h01 = 0.15625, h10 = 0.140625 -> 15.625 + 28.125 */
    CHECK(feq(L->panes[pic].tx, 15.625f + 0.140625f * 20 * 10) && L->panes[pic].vis == 1 && L->mats[0].white[0] == 7);
    CHECK(L->panes[pic].alpha == 205);      /* CLVC alpha hermite 0 -> 300 over 0..4, t = .625: 205.08 */
    lyt_anim(L, &p.A, -1, 0);
    CHECK(feq(L->panes[pic].tx, 0) && feq(L->mats[0].tsrt[3], 1));
    lyt_anim(L, &p.A, -1, 4);               /* CLTS hermite 1 -> 5 over 0..8, flat: t = .5 -> 3 */
    CHECK(feq(L->mats[0].tsrt[3], 3));
    lyt_anim(L, &p.A, -1, -1);              /* last frame */
    CHECK(feq(L->panes[pic].tx, 100) && L->panes[pic].vis == 0 && feq(L->mats[0].tsrt[3], 5));
    lyt_anim(L, &p.A, -1, 1e6f);
    CHECK(feq(L->panes[pic].tx, 100));
    /* subtree: from W_wnd only W_wnd changes */
    lyt_reset(L);
    lyt_anim(L, &p.A, wnd, -1);
    CHECK(feq(L->panes[pic].tx, 5) && feq(L->panes[wnd].h, 77) && L->mats[0].white[0] == 0xFB);
    /* material animation is limited to materials used inside the subtree: mat_a (P_pic, W_wnd frame) is not in B_btn's */
    lyt_reset(L);
    lyt_anim(L, &p.A, bnd, -1);
    CHECK(L->mats[0].white[0] == 0xFB && feq(L->panes[pic].tx, 5));
    /* remap: P_pic's entry applied to P_pi2 */
    lyt_reset(L);
    lyt_anim_as(L, &p.A, -1, 5, "c", "2");
    CHECK(feq(L->panes[pi2].tx, 75) && feq(L->panes[pic].tx, 5));
    lyt_reset(L);
    lyt_anim_as(L, &p.A, -1, 5, "C", "2");  /* case-insensitive suffix */
    CHECK(feq(L->panes[pi2].tx, 75));
    /* text overrides and drawing */
    lyt_reset(L);
    text_sum = 0;
    lyt_draw(L, text_cb);
    CHECK(text_sum == 2 * ('H' + 'i'));
    static const u16 over[] = {'a', 'b', 'c'};
    lyt_set_text(L, "T_txt", over, 3);
    text_sum = 0;
    lyt_draw(L, text_cb);
    CHECK(text_sum == 2 * ('a' + 'b' + 'c'));
    lyt_set_vis(L, "T_txt", 0);
    text_sum = 0;
    lyt_draw(L, text_cb);
    CHECK(text_sum == 0);
    lyt_set_vis(L, "T_txt", -1);
    lyt_set_text(L, "T_txt", NULL, 0);
    CHECK(stub3ds_quads > 0 && stub3ds_attribs == stub3ds_quads * 12);
    exercise(&p);
    pair_close(&p);
    CHECK(stub3ds_live_tex == 0);
}

/* ---------------- truncations ---------------- */
static void test_truncate(void) {
    int lok = 0, aok = 0;
    for (uint32_t cut = 0; cut <= lyt.n; cut++) {
        Pair p;
        pair_open(&p, lyt.b, cut, lan.b, cut < lan.n ? cut : lan.n);
        lok += p.lok; aok += p.aok;
        if (p.lok) CHECK(p.L.npanes <= 6);
        exercise(&p);
        pair_close(&p);
    }
    /* the header (0x14 bytes) is enough to load an empty layout / animation; nothing past the cut is read (ASan) */
    CHECK(lok == (int)(lyt.n + 1 - 0x14) && aok > 0);
}

/* ---------------- targeted corruption ---------------- */
static const uint32_t BAD[] = {0xFFFFFFFF, 0xFFFFFFF0, 0x80000000, 0x7FFFFFFF, 0x10000, 0xFFFF, 0, 1, 2, 3, 7};
static void with_lyt(const Buf *b) {
    Pair p;
    pair_open(&p, b->b, b->n, lan.b, lan.n);
    exercise(&p);
    pair_close(&p);
}
static void with_lan(const Buf *b) {
    Pair p;
    pair_open(&p, lyt.b, lyt.n, b->b, b->n);
    exercise(&p);
    pair_close(&p);
}
static void test_targeted(void) {
    static Buf b;
    uint32_t extra[] = {lyt.n, lyt.n - 1, lyt.n + 1, lyt.n - 2};
    /* every u32 / u16 field of the layout (header, section sizes, counts, offsets) set to each bad value */
    for (uint32_t at = 0; at + 4 <= lyt.n; at += 2)
        for (unsigned v = 0; v < sizeof BAD / sizeof BAD[0] + 4; v++) {
            b = lyt;
            uint32_t x = v < sizeof BAD / sizeof BAD[0] ? BAD[v] : extra[v - sizeof BAD / sizeof BAD[0]];
            if (at & 2) set16(&b, at, x); else set32(&b, at, x);
            with_lyt(&b);
        }
    /* section count larger than the file; header size pointing past the end / into the middle of a section */
    b = lyt; set16(&b, 0x10, 0xFFFF); with_lyt(&b);
    b = lyt; set16(&b, 6, (uint16_t)(lyt.n - 4)); with_lyt(&b);
    b = lyt; set16(&b, 6, 0x15); with_lyt(&b);
    /* overlapping: a section whose size covers the rest of the file, text offset odd / at the last byte */
    b = lyt; set32(&b, TXT_OFF + 4, lyt.n - TXT_OFF); with_lyt(&b);
    b = lyt; set32(&b, TXT_OFF + 0x58, 0x6D); with_lyt(&b);
    b = lyt; set32(&b, TXT_OFF + 0x58, rd32b(&lyt, TXT_OFF + 4) - 2); with_lyt(&b);
    b = lyt; set32(&b, WND_OFF + 0x60, 0x68 - 2); set32(&b, WND_OFF + 0x64, rd32b(&lyt, WND_OFF + 4) - 4); b.b[WND_OFF + 0x5C] = 9; with_lyt(&b);
    b = lyt; set16(&b, PIC_OFF + 0x5C, 0xFFFF); with_lyt(&b);
    /* NaN / infinity transforms */
    b = lyt; setf(&b, PIC_OFF + 0x24, NAN); setf(&b, PIC_OFF + 0x3C, INFINITY); with_lyt(&b);

    for (uint32_t at = 0; at + 4 <= lan.n; at += 2)
        for (unsigned v = 0; v < sizeof BAD / sizeof BAD[0]; v++) {
            b = lan;
            if (at & 2) set16(&b, at, BAD[v]); else set32(&b, at, BAD[v]);
            with_lan(&b);
        }
    /* curve values that are not numbers / do not fit an int: colours, alpha, texture pattern index */
    static const float FV[] = {NAN, INFINITY, -INFINITY, 1e30f, -1e30f, 4294967296.0f, -2147483904.0f};
    for (unsigned v = 0; v < sizeof FV / sizeof FV[0]; v++)
        for (uint32_t at = PAI_OFF; at + 4 <= lan.n; at += 4) {
            b = lan;
            setf(&b, at, FV[v]);
            with_lan(&b);
        }
}

/* curve type 2 (hermite) on the texture pattern with a value that does not fit an int (regression) */
static void test_regress_cast(void) {
    static const Ent e[] = {{"mat_a", 1, 2, {{"CLTP", 1, {{0, 0, 2, 1, {{0, 1e30f, 0}}}}},
                                             {"CLMC", 2, {{0, 0, 2, 1, {{0, NAN, 0}}}, {0, 4, 2, 1, {{0, -1e30f, 0}}}}}}}};
    Buf keep = lan;
    lan_build(e, 1);
    Pair p;
    pair_open(&p, lyt.b, lyt.n, lan.b, lan.n);
    CHECK(p.lok && p.aok);
    int tex = p.L.mats[0].tex;
    lyt_anim(&p.L, &p.A, -1, -1);
    CHECK(p.L.mats[0].tex == tex && p.L.mats[0].black[0] == 0 && p.L.mats[0].white[0] == 0);
    pair_close(&p);
    lan = keep;
}

/* one hermite key whose frame is NaN: the value is the key's, nothing past the one-key table is read (regression) */
static void test_regress_onekey(void) {
    static const Ent e[] = {{"P_pic", 0, 1, {{"CLPA", 2, {{0, 0, 2, 1, {{NAN, 42, 0}}}, {0, 1, 2, 1, {{3, 7, 0}}}}}}}};
    Buf keep = lan;
    lan_build(e, 1);
    Pair p;
    pair_open(&p, lyt.b, lyt.n, lan.b, lan.n);
    CHECK(p.lok && p.aok);
    int pic = lyt_find(&p.L, "P_pic");
    static const float FR[] = {-1, 0, 2, 5};
    for (unsigned i = 0; i < 4; i++) {
        lyt_reset(&p.L);
        lyt_anim(&p.L, &p.A, -1, FR[i]);
        CHECK(feq(p.L.panes[pic].tx, 42) && feq(p.L.panes[pic].ty, 7));
    }
    pair_close(&p);
    lan = keep;
}

/* layout without mat1 (and an empty one): reset / animate / draw with no material table (regression) */
static void test_regress_nomat(void) {
    static Buf b;
    memset(&b, 0, sizeof b);
    put32(&b, 0x54594C43); put16(&b, 0xFEFF); put16(&b, 0x14); put32(&b, 0x02020000); put32(&b, 0); put16(&b, 1); put16(&b, 0);
    uint32_t s = sec_begin(&b, "pan1"); pane_head(&b, 1, 0, 255, "P_pic", 0, 0, 1, 1, 1, 1); sec_end(&b, s);
    set32(&b, 0xC, b.n);
    Pair p;
    pair_open(&p, b.b, b.n, lan.b, lan.n);
    CHECK(p.lok && p.L.nmats == 0 && p.L.npanes == 1);
    exercise(&p);
    pair_close(&p);
    Layout L;
    memset(&L, 0, sizeof L);
    lyt_reset(&L);                          /* zeroed layout (what a failed lyt_load leaves) */
    lyt_update(&L);
    lyt_free(&L);
}

/* text in a section at an odd file offset: the u16 pointer handed to the text callback must stay aligned (regression) */
static void test_regress_align(void) {
    static Buf b;
    memset(&b, 0, sizeof b);
    put32(&b, 0x54594C43); put16(&b, 0xFEFF); put16(&b, 0x15); put32(&b, 0x02020000); put32(&b, 0); put16(&b, 1); put16(&b, 0);
    put8(&b, 0);                            /* header size 0x15: the txt1 section starts at an odd offset */
    uint32_t s = b.n;
    putname(&b, "txt1", 4); put32(&b, 0);
    pane_head(&b, 1, 0, 255, "T_txt", 0, 0, 1, 1, 10, 10);
    put16(&b, 4); put16(&b, 2); put16(&b, 0); put16(&b, 0); put8(&b, 0); putz(&b, 3); put32(&b, 0x70);
    putz(&b, 16 + 4);
    put16(&b, 'A'); put16(&b, 0);
    set32(&b, s + 4, b.n - s);
    set32(&b, 0xC, b.n);
    Pair p;
    pair_open(&p, b.b, b.n, lan.b, lan.n);
    CHECK(p.lok && p.L.npanes == 1);
    if (p.L.panes[0].text) CHECK(!((uintptr_t)p.L.panes[0].text & 1));
    exercise(&p);
    pair_close(&p);
}

/* deleting every texture and loading again: a slot reused for a missing texture must not keep the deleted one (regression) */
static void test_regress_texfree(void) {
    Pair p;
    pair_open(&p, lyt.b, lyt.n, lan.b, lan.n);
    lyt_free(&p.L); lanim_free(&p.A); larc_close(&p.a);
    lyt_tex_free_all();
    /* same layout, but the archive has no t.bclim: slot 0 now belongs to a texture that failed to load */
    DFile f[2] = {{"x.bclyt", lyt.b, lyt.n}, {"x.bclan", lan.b, lan.n}};
    LArc a;
    a.buf = darc_make(f, 2, &a.size);
    Layout L;
    LAnim A;
    CHECK(lyt_load(&L, &a, "x.bclyt") && lanim_load(&A, &a, "x.bclan"));
    lyt_draw(&L, text_cb);                  /* would bind the deleted texture (use after free in the stub) */
    lyt_anim(&L, &A, -1, -1);
    lyt_draw(&L, text_cb);
    lyt_free(&L); lanim_free(&A); larc_close(&a);
    lyt_tex_free_all();
    CHECK(stub3ds_live_tex == 0);
}

/* deep nesting: more pas1 than the parent stack holds, and unbalanced pae1 */
static void test_nesting(void) {
    static Buf b;
    memset(&b, 0, sizeof b);
    put32(&b, 0x54594C43); put16(&b, 0xFEFF); put16(&b, 0x14); put32(&b, 0x02020000); put32(&b, 0); put16(&b, 0); put16(&b, 0);
    int ns = 0;
    for (int i = 0; i < 40; i++) {
        char nm[16];
        snprintf(nm, sizeof nm, "N_%d", i);
        uint32_t s = sec_begin(&b, "pan1"); pane_head(&b, 1 | 2, 0, 250, nm, 1, 1, 1, 1, 1, 1); sec_end(&b, s); ns++;
        s = sec_begin(&b, "pas1"); sec_end(&b, s); ns++;
    }
    for (int i = 0; i < 45; i++) { uint32_t s = sec_begin(&b, "pae1"); sec_end(&b, s); ns++; }
    uint32_t s = sec_begin(&b, "pan1"); pane_head(&b, 1, 0, 255, "N_last", 0, 0, 1, 1, 1, 1); sec_end(&b, s); ns++;
    set16(&b, 0x10, ns); set32(&b, 0xC, b.n);
    Pair p;
    pair_open(&p, b.b, b.n, lan.b, lan.n);
    CHECK(p.lok && p.L.npanes == 41);
    CHECK(p.L.panes[31].parent == 30 && p.L.panes[33].parent == 31);   /* stack full at 32: deeper panes stay at level 32 */
    CHECK(p.L.panes[40].parent == -1);
    lyt_update(&p.L);
    CHECK(feq(p.L.gx[32], 33) && feq(p.L.gx[39], 33));
    exercise(&p);
    pair_close(&p);
}

/* ---------------- random mutations (fixed seed) ---------------- */
static uint32_t rng = 0x5EED1234;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static void mutate(Buf *b, const Buf *src) {
    *b = *src;
    int k = 1 + rnd() % 6;
    for (int i = 0; i < k; i++) {
        uint32_t at = rnd() % b->n;
        switch (rnd() % 6) {
        case 0: case 1: b->b[at] = (uint8_t)rnd(); break;
        case 2: if (at + 4 <= b->n) set32(b, at & ~3u, BAD[rnd() % (sizeof BAD / sizeof BAD[0])]); break;
        case 3: if (at + 2 <= b->n) set16(b, at & ~1u, rnd() % 3 ? rnd() % 0x100 : 0xFFFF); break;
        case 4: if (at + 4 <= b->n) set32(b, at & ~3u, rnd() % b->n); break;              /* in-range but wrong offset */
        default: if (at + 4 <= b->n) { float f[] = {NAN, INFINITY, -1, 1e20f}; setf(b, at & ~3u, f[rnd() % 4]); } break;
        }
    }
    if (rnd() % 8 == 0) b->n = rnd() % (b->n + 1);
}
static int fuzz_iters = 20000;
static void test_fuzz(void) {
    static Buf ml, ma;
    int loaded = 0;
    for (int it = 0; it < fuzz_iters; it++) {
        int which = rnd() % 3;              /* 0: layout, 1: animation, 2: both */
        if (which != 1) mutate(&ml, &lyt); else ml = lyt;
        if (which != 0) mutate(&ma, &lan); else ma = lan;
        Pair p;
        pair_open(&p, ml.b, ml.n, ma.b, ma.n);
        loaded += p.lok;
        exercise(&p);
        pair_close(&p);
    }
    CHECK(loaded > fuzz_iters / 4);
    CHECK(stub3ds_live_tex == 0);
    printf("test_lyt: %d mutations, %d layouts loaded\n", fuzz_iters, loaded);
}

int main(int argc, char **argv) {
    if (argc > 1) fuzz_iters = atoi(argv[1]);             /* optional: iterations and seed for a longer local run */
    if (argc > 2) rng = (uint32_t)strtoul(argv[2], NULL, 0) | 1;
    clim_build();
    lyt_build();
    lan_build(ENTS, NENTS);
    CHECK(lyt.n < sizeof lyt.b && lan.n < sizeof lan.b && NSEC_LYT == 12);
    lyt_init_gfx();
    test_valid();
    test_truncate();
    test_targeted();
    test_regress_cast();
    test_regress_onekey();
    test_regress_nomat();
    test_regress_align();
    test_regress_texfree();
    test_nesting();
    printf("test_lyt: %d fixed cases (truncations, bad fields, regressions)\n", n_cases);
    test_fuzz();
    CHECK_DONE("test_lyt");
}
