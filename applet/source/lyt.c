/* Minimal CTR layout runtime — see lyt.h.  Independent implementation from the file
 * formats only (BCLYT/BCLIM/BCLAN/MSBT/DARC/LZ11); no Nintendo code or data is included. */
#include "lyt.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "lyt_shbin.h"

#include "lfmt.h"

static u16 rd16(const u8 *p) { return lf_rd16(p); }
static u32 rd32(const u8 *p) { return lf_rd32(p); }
static float rdf(const u8 *p) { u32 v = rd32(p); float f; memcpy(&f, &v, 4); return f; }

/* ---------------- LZ11 + DARC ---------------- */
#define LZ_MAX (8u << 20)   /* largest archive we accept decompressed (stock swkbd archives are well under 1 MB) */

/* Two heaps (main.c): the regular one also holds the caller's picture, which for the HOME Menu in 3D takes 1.2 of its 1.8 MB. A
 * board could then not be loaded again after another one (tabs: the keys were gone), while the linear heap had over 1 MB
 * free. So files are read and unpacked there, and the larger parts of a layout are kept there. */
static void *big_get(size_t n) { void *p = linearAlloc(n); return p ? p : malloc(n); }
static void *mem_get(size_t n) { void *p = n < 2048 ? malloc(n) : NULL; return p ? p : big_get(n); }
static void *mem_zero(size_t n, size_t size) { void *p = mem_get(n * size); if (p) memset(p, 0, n * size); return p; }
static void mem_put(void *p) {
    if (!p) return;
    if (linearGetSize(p)) linearFree(p); else free(p);
}

static u8 *read_file(const char *path, u32 *size) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    u8 *b = NULL;
    long n = -1;
    if (!fseek(f, 0, SEEK_END)) n = ftell(f);
    if (n > 0 && n <= (long)LZ_MAX && !fseek(f, 0, SEEK_SET)) {
        b = big_get(n);
        if (b && fread(b, 1, n, f) != (size_t)n) { mem_put(b); b = NULL; }
    }
    fclose(f);
    *size = b ? (u32)n : 0;
    return b;
}

static u8 *load_lz(const char *path, u32 *size) {
    u32 n;
    u8 *raw = read_file(path, &n);
    if (!raw) return NULL;
    if (raw[0] == 0x11) {
        u8 *d = lf_lz11_to(raw, n, LZ_MAX, size, big_get, mem_put);
        mem_put(raw);
        return d;
    }
    *size = n;
    return raw;
}

bool larc_open(LArc *a, const char *path) {
    a->buf = load_lz(path, &a->size);
    if (a->buf && a->size > 0x1C && !memcmp(a->buf, "darc", 4)) return true;
    larc_close(a);
    return false;
}
void larc_close(LArc *a) { mem_put(a->buf); a->buf = NULL; a->size = 0; }

const u8 *larc_get(const LArc *a, const char *name, u32 *size) {
    return a->buf ? lf_darc_get(a->buf, a->size, name, size) : NULL;
}

/* ---------------- MSBT ---------------- */
bool lmsg_open(LMsg *m, const char *path) {
    m->buf = load_lz(path, &m->size);
    if (m->buf && m->size >= 0x20 && !memcmp(m->buf, "MsgStdBn", 8)) return true;
    mem_put(m->buf);
    m->buf = NULL;
    m->size = 0;
    return false;
}

const u16 *lmsg_get(const LMsg *m, const char *label, u32 *len) {
    return m->buf ? lf_msbt_get(m->buf, m->size, label, len) : NULL;
}

/* ---------------- textures ---------------- */
#define MAXTEX 160
static struct { char name[32]; C3D_Tex tex; u16 w, h; bool ok; u8 fmt; } texs[MAXTEX];
static int ntexs;
static const GPU_TEXCOLOR CLIM2GPU[14] = {GPU_L8, GPU_A8, GPU_LA4, GPU_LA8, GPU_HILO8, GPU_RGB565, GPU_RGB8,
                                          GPU_RGBA5551, GPU_RGBA4, GPU_RGBA8, GPU_ETC1, GPU_ETC1A4, GPU_L4, GPU_A4};

static int tex_get(const LArc *a, const char *name) {
    for (int i = 0; i < ntexs; i++)
        if (!strcmp(texs[i].name, name)) return i;
    if (ntexs >= MAXTEX) return -1;
    int id = ntexs++;
    snprintf(texs[id].name, sizeof texs[id].name, "%s", name);
    u32 sz;
    const u8 *d = larc_get(a, name, &sz);
    if (!d || sz < 0x28 || memcmp(d + sz - 0x28, "CLIM", 4)) return id;
    const u8 *f = d + sz - 0x28;
    u16 w = rd16(f + 0x1C), h = rd16(f + 0x1E);
    u32 fmt = rd32(f + 0x20);
    if (fmt >= 14 || !w || !h || w > 1024 || h > 1024) return id;   /* PICA textures are at most 1024x1024 */
    u16 tw = 8, th = 8;
    while (tw < w) tw <<= 1;
    while (th < h) th <<= 1;
    C3D_Tex *t = &texs[id].tex;
    if (!C3D_TexInit(t, tw, th, CLIM2GPU[fmt])) return id;
    u32 n = sz - 0x28 < t->size ? sz - 0x28 : t->size;
    memcpy(t->data, d, n);
    C3D_TexFlush(t);
    C3D_TexSetFilter(t, GPU_LINEAR, GPU_LINEAR);
    texs[id].w = w; texs[id].h = h; texs[id].fmt = fmt; texs[id].ok = true;
    return id;
}

void lyt_tex_free_all(void) {   /* clear ok too: tex_get reuses the slots, and keeps ok when the next texture fails to load */
    for (int i = 0; i < ntexs; i++) if (texs[i].ok) C3D_TexDelete(&texs[i].tex);
    memset(texs, 0, sizeof texs);
    ntexs = 0;
}

/* ---------------- layouts ---------------- */
static void cpy_name(char *dst, const u8 *src, int n) { memcpy(dst, src, n); dst[n] = 0; }

/* name string at sec[off] that ends inside the section (NULL otherwise) */
static const char *sec_str(const u8 *sec, u32 ssz, u32 off) {
    if (off >= ssz || !memchr(sec + off, 0, ssz - off)) return NULL;
    return (const char *)sec + off;
}
static s16 idx_or_none(u32 i, int n) { return i < (u32)n ? (s16)i : -1; }

bool lyt_load(Layout *L, const LArc *a, const char *name) {
    memset(L, 0, sizeof *L);
    u32 sz;
    const u8 *src = larc_get(a, name, &sz);
    if (!src || sz < 0x14 || memcmp(src, "CLYT", 4)) return false;
    L->file = mem_get(sz);
    if (!L->file) return false;
    memcpy(L->file, src, sz);
    L->size = sz;
    const u8 *d = L->file;
    u16 nsec = rd16(d + 0x10);
    L->panes = mem_zero(nsec ? nsec : 1, sizeof(LPane));
    if (!L->panes) { lyt_free(L); return false; }
    s16 texmap[128];
    int ntl = 0;
    s16 stack[32];
    int sp = 0, last = -1;
    u32 o = rd16(d + 6);
    for (int s = 0; s < nsec && lf_in(sz, o, 8); s++) {
        const u8 *p = d + o;
        u32 ssz = rd32(p + 4);
        if (ssz < 8 || !lf_in(sz, o, ssz)) break;   /* truncated or corrupt section: keep what was read */
        if (!memcmp(p, "txl1", 4) && ssz >= 0xC) {
            int n = rd16(p + 8);
            for (int i = 0; i < n && ntl < 128; i++) {
                const char *tn = lf_in(ssz, 0xC + 4 * i, 4) ? sec_str(p + 0xC, ssz - 0xC, rd32(p + 0xC + 4 * i)) : NULL;
                texmap[ntl++] = tn ? tex_get(a, tn) : -1;
            }
        } else if (!memcmp(p, "mat1", 4) && ssz >= 0xC && !L->mats) {
            int n = rd16(p + 8);
            if (n > (int)((ssz - 0xC) / 4)) n = (ssz - 0xC) / 4;
            L->mats = mem_zero(n ? n : 1, sizeof(LMat));
            if (!L->mats) { lyt_free(L); return false; }
            L->nmats = n;
            for (int i = 0; i < n; i++) {
                LMat *M = &L->mats[i];
                M->tex = -1;
                M->tsrt[3] = M->tsrt[4] = 1;
                u32 mo = rd32(p + 0xC + 4 * i);
                if (!lf_in(ssz, mo, 0x34)) continue;
                const u8 *m = p + mo;
                cpy_name(M->name, m, 20);
                memcpy(M->black, m + 0x14, 4);
                memcpy(M->white, m + 0x18, 4);
                u32 fl = rd32(m + 0x30);
                int ntex = fl & 3, nsrt = (fl >> 2) & 3;
                if (!lf_in(ssz, mo + 0x34, 4 * ntex + (nsrt ? 20 : 0))) continue;
                const u8 *q = m + 0x34;
                if (ntex) {
                    int ti = rd16(q);
                    M->tex = ti < ntl ? texmap[ti] : -1;
                    M->wrap_s = q[2] & 3;
                    M->wrap_t = q[3] & 3;
                }
                q += 4 * ntex;
                if (nsrt) for (int k = 0; k < 5; k++) M->tsrt[k] = rdf(q + 4 * k);
            }
        } else if (!memcmp(p, "pas1", 4)) {
            if (sp < 32) stack[sp++] = last;
        } else if (!memcmp(p, "pae1", 4)) {
            if (sp) sp--;
        } else if ((!memcmp(p, "pan1", 4) || !memcmp(p, "pic1", 4) || !memcmp(p, "txt1", 4) || !memcmp(p, "wnd1", 4) ||
                    !memcmp(p, "bnd1", 4)) && ssz >= 0x4C) {
            LPane *P = &L->panes[L->npanes];
            u8 type = p[0] == 'p' ? (p[1] == 'a' ? LP_PANE : LP_PIC) : p[0] == 't' ? LP_TXT : p[0] == 'w' ? LP_WND : LP_BND;
            static const u8 MIN[] = {[LP_PANE] = 0x4C, [LP_PIC] = 0x60, [LP_TXT] = 0x6C, [LP_WND] = 0x68, [LP_BND] = 0x4C};
            if (ssz < MIN[type]) { o += ssz; continue; }
            P->type = type;
            P->flags = p[8]; P->vis = p[8] & 1; P->origin = p[9] % 9; P->alpha = p[10];
            cpy_name(P->name, p + 12, 16);
            P->parent = sp ? stack[sp - 1] : -1;
            P->tx = rdf(p + 0x24); P->ty = rdf(p + 0x28);
            P->sx = rdf(p + 0x3C); P->sy = rdf(p + 0x40);
            P->w = rdf(p + 0x44); P->h = rdf(p + 0x48);
            P->mat = P->cmat = -1;
            for (int k = 0; k < 4; k++) P->fmat[k] = -1;
            memset(P->vc, 255, sizeof P->vc);
            if (P->type == LP_PIC) {
                memcpy(P->vc, p + 0x4C, 16);
                P->mat = rd16(p + 0x5C);
                if (p[0x5E] && ssz >= 0x80) for (int k = 0; k < 8; k++) P->uv[k] = rdf(p + 0x60 + 4 * k);
                else { float u[8] = {0, 0, 1, 0, 0, 1, 1, 1}; memcpy(P->uv, u, sizeof u); }
            } else if (P->type == LP_TXT) {
                P->mat = rd16(p + 0x50);
                P->tpos = p[0x54];
                u32 to = rd32(p + 0x58);
                memcpy(P->fcol[0], p + 0x5C, 4);
                memcpy(P->fcol[1], p + 0x60, 4);
                P->fw = rdf(p + 0x64); P->fh = rdf(p + 0x68);
                if (to && !((o + to) & 1) && lf_in(ssz, to, 2)) {   /* u16 text: even file offset (file is malloc'd) */
                    P->text = (const u16 *)(p + to);
                    u32 room = (ssz - to) / 2;
                    while (P->text_len < room && P->text_len < 0xFFFF && P->text[P->text_len]) P->text_len++;
                }
            } else if (P->type == LP_WND) {
                P->nframes = p[0x5C] > 4 ? 4 : p[0x5C];
                u32 co = rd32(p + 0x60), fo = rd32(p + 0x64);
                if (lf_in(ssz, co, 20)) {
                    const u8 *c = p + co;
                    memcpy(P->cvc, c, 16);
                    P->cmat = rd16(c + 16);
                    if (c[18] && lf_in(ssz, co + 20, 32)) for (int k = 0; k < 8; k++) P->cuv[k] = rdf(c + 20 + 4 * k);
                }
                if (!lf_in(ssz, fo, 4 * P->nframes)) P->nframes = 0;
                for (int k = 0; k < P->nframes; k++) {
                    u32 fr = rd32(p + fo + 4 * k);
                    if (!lf_in(ssz, fr, 3)) { P->nframes = k; break; }
                    P->fmat[k] = rd16(p + fr);
                    P->fflip[k] = p[fr + 2];
                }
            }
            last = L->npanes++;
        }
        o += ssz;
    }
    int n = L->npanes;
    for (int i = 0; i < n; i++) {   /* material indices outside the table = no material (draw checks >= 0) */
        LPane *P = &L->panes[i];
        P->mat = idx_or_none((u16)P->mat, L->nmats);
        P->cmat = idx_or_none((u16)P->cmat, L->nmats);
        for (int k = 0; k < 4; k++) P->fmat[k] = idx_or_none((u16)P->fmat[k], L->nmats);
    }
    L->base_panes = mem_get((n ? n : 1) * sizeof(LPane));
    L->base_mats = mem_get((L->nmats ? L->nmats : 1) * sizeof(LMat));
    L->otext = mem_zero(n ? n : 1, sizeof *L->otext);
    L->olen = mem_zero(n ? n : 1, sizeof *L->olen);
    L->ovis = mem_get(n ? n : 1);
    L->gx = mem_zero((n ? n : 1) * 5, sizeof(float));
    L->gvis = mem_zero(n ? n : 1, 1);
    if (!L->base_panes || !L->base_mats || !L->otext || !L->olen || !L->ovis || !L->gx || !L->gvis) { lyt_free(L); return false; }
    memcpy(L->base_panes, L->panes, n * sizeof(LPane));
    if (L->nmats) memcpy(L->base_mats, L->mats, L->nmats * sizeof(LMat));
    memset(L->ovis, -1, n);
    float *f = L->gx;
    L->gy = f + n; L->gsx = f + 2 * n; L->gsy = f + 3 * n; L->ga = f + 4 * n;
    return true;
}

void lyt_free(Layout *L) {
    mem_put(L->file); mem_put(L->panes); mem_put(L->base_panes); mem_put(L->mats); mem_put(L->base_mats);
    mem_put(L->otext); mem_put(L->olen); mem_put(L->ovis); mem_put(L->gx); mem_put(L->gvis);
    memset(L, 0, sizeof *L);
}

int lyt_find(const Layout *L, const char *pane) {
    for (int i = 0; i < L->npanes; i++)
        if (!strcmp(L->panes[i].name, pane)) return i;
    return -1;
}
static int mat_find(const Layout *L, const char *name) {
    for (int i = 0; i < L->nmats; i++)
        if (!strcmp(L->mats[i].name, name)) return i;
    return -1;
}

void lyt_reset(Layout *L) {   /* mats is NULL for a layout without mat1, everything is NULL after a failed lyt_load */
    if (L->npanes) memcpy(L->panes, L->base_panes, L->npanes * sizeof(LPane));
    if (L->nmats) memcpy(L->mats, L->base_mats, L->nmats * sizeof(LMat));
}
void lyt_set_text(Layout *L, const char *pane, const u16 *s, u16 len) {
    int i = lyt_find(L, pane);
    if (i >= 0) { L->otext[i] = s; L->olen[i] = len; }
}
void lyt_set_vis(Layout *L, const char *pane, int vis) {
    int i = lyt_find(L, pane);
    if (i >= 0) L->ovis[i] = vis;
}

/* ---------------- animations ---------------- */
/* p[0, n) lies inside the animation file */
static bool ain(const LAnim *A, const u8 *p, u32 n) {
    return p >= A->file && lf_in(A->size, (u32)(p - A->file), n);
}
/* base + off when [base + off, + n) lies inside the file (base itself must be inside it), NULL otherwise. The offset is
 * checked as a file position before any pointer is formed: `base + off` with a hostile u32 first and ain() after only
 * held because pointers are 32-bit on the console (on a 64-bit host the (u32) cast in ain() let it read 4 GB away). */
static const u8 *aat(const LAnim *A, const u8 *base, u32 off, u32 n) {
    u32 b = (u32)(base - A->file);
    if (off > A->size - b || !lf_in(A->size, b + off, n)) return NULL;
    return base + off;
}
/* next "pai1" section of the file from *o on (bounds-checked), NULL when none is left */
static const u8 *next_pai1(const LAnim *A, u32 *o, int *s, int nsec, u32 *ssz) {
    for (; *s < nsec && lf_in(A->size, *o, 8); (*s)++) {
        const u8 *p = A->file + *o;
        u32 n = rd32(p + 4);
        if (n < 8 || !lf_in(A->size, *o, n)) return NULL;
        *o += n;
        if (!memcmp(p, "pai1", 4) && n >= 0x14) { (*s)++; *ssz = n; return p; }
    }
    return NULL;
}

bool lanim_load(LAnim *A, const LArc *a, const char *name) {
    memset(A, 0, sizeof *A);
    u32 sz;
    const u8 *src = larc_get(a, name, &sz);
    if (!src || sz < 0x14 || memcmp(src, "CLAN", 4)) return false;
    A->file = mem_get(sz);
    if (!A->file) return false;
    memcpy(A->file, src, sz);
    A->size = sz;
    u32 o = rd16(src + 6), ssz;
    int s = 0, nsec = rd16(src + 0x10);
    for (const u8 *p; (p = next_pai1(A, &o, &s, nsec, &ssz));) {
        int nt = rd16(p + 0xC);
        for (int i = 0; i < nt && A->ntex < 64; i++) {
            const char *tn = lf_in(ssz, 0x14 + 4 * i, 4) ? sec_str(p + 0x14, ssz - 0x14, rd32(p + 0x14 + 4 * i)) : NULL;
            A->tex[A->ntex++] = tn ? tex_get(a, tn) : -1;
        }
    }
    return true;
}
void lanim_free(LAnim *A) { mem_put(A->file); A->file = NULL; A->size = 0; A->ntex = 0; }

/* ---------------- regional variants ---------------- */
/* Compared file by file (stock keyboards of all six regions):
 *   Keytop_qwerty_cn (KOR, CHN): the space bar is 36 px longer and the two language keys stand further right than on
 *     Keytop_qwerty (JPN, USA, EUR) and Keytop_qwerty_tw (TWN), where T_romanKey_00 / _01 sit on the other key and a third
 *     key follows. _tw and the grid of TWN also have pictures over single keys (P_key_patch_*).
 *   Keytop_50on_cn (CHN, TWN): the two kana keys are called ..._00.
 *   tabs at the bottom: KeytopModeSelect_2p (KOR), _2p_TW (TWN), _3p (CHN), KeytopModeSelect with four (JPN, USA, EUR).
 * Everything else has the same panes. */
static const struct { const char *file, *from, *to; } RENAME[] = {
    {"Keytop_qwerty", "T_romanKey_00", "T_romanKey_01"}, {"Keytop_qwerty", "T_romanKey_01", "T_romanKey_00"},
    {"Keytop_qwerty_tw", "T_romanKey_00", "T_romanKey_01"}, {"Keytop_qwerty_tw", "T_romanKey_01", "T_romanKey_00"},
    {"Keytop_50on_cn", "N_key_hira_00", "N_key_hira"}, {"Keytop_50on_cn", "P_key_hira_00", "P_key_hira"},
    {"Keytop_50on_cn", "T_key_hira_00", "T_key_hira"}, {"Keytop_50on_cn", "N_key_kata_00", "N_key_kata"},
    {"Keytop_50on_cn", "P_key_kata_00", "P_key_kata"}, {"Keytop_50on_cn", "T_key_kata_00", "T_key_kata"},
    /* the last tab has the right end's picture: it becomes the second of two */
    {"KeytopModeSelect_3p", "P_ktpMode_02", "P_ktpMode_01"}, {"KeytopModeSelect_3p", "P_ktpMode_01", "P_ktpMode_02"},
    {"KeytopModeSelect_3p", "T_ktpMode_02", "T_ktpMode_01"}, {"KeytopModeSelect_3p", "T_ktpMode_01", "T_ktpMode_02"},
    {"KeytopModeSelect", "P_ktpMode_03", "P_ktpMode_01"}, {"KeytopModeSelect", "P_ktpMode_01", "P_ktpMode_03"},
    {"KeytopModeSelect", "T_ktpMode_03", "T_ktpMode_01"}, {"KeytopModeSelect", "T_ktpMode_01", "T_ktpMode_03"},
};
static const char *new_name(const char *file, const char *name) {
    for (size_t i = 0; i < sizeof RENAME / sizeof *RENAME; i++)
        if (!strcmp(RENAME[i].file, file) && !strcmp(RENAME[i].from, name)) return RENAME[i].to;
    return NULL;
}
static const struct { const char *name; float x, y, w, h; } PLACE[] = {   /* as in the Korean files */
    {"N_Key_Spc", 21, -58, 134, 22}, {"P_key_Spc", 1, 0, 136, 22}, {"T_key_Spc", 0, 1, 132, 20}, {"T_key_Tra", 0, 1, 132, 20},
    {"N_romanKey_00", 107, -54, 34, 22}, {"T_romanKey_01", 1, 1, 30, 20}, {"N_romanKey_01", 141, -54, 34, 22},
    {"T_romanKey_00", 0, 1, 32, 20}, {"B_key_Spc", 21, -58, 136, 22}, {"B_romanKey_00", 107, -58, 35, 22},
    {"B_romanKey_01", 142, -58, 33, 22},
    {"P_ktpMode_00", -38, -83, 76, 22}, {"T_ktpMode_00", 1, 0, 70, 22}, {"P_ktpMode_01", 38, -83, 76, 22},
    {"T_ktpMode_01", 1, 0, 70, 22}, {"B_ktpMode_00", -38, -83, 76, 22}, {"B_ktpMode_01", 38, -83, 76, 22},
};
enum { N_PLACE_KEYS = 11, N_PLACE = sizeof PLACE / sizeof *PLACE };

void lyt_unify(Layout *L, const char *file) {
    bool keys = !strcmp(file, "Keytop_qwerty") || !strcmp(file, "Keytop_qwerty_tw");
    bool tabs = !strcmp(file, "KeytopModeSelect") || !strcmp(file, "KeytopModeSelect_3p");
    for (int i = 0; i < L->npanes; i++) {
        LPane *P = &L->base_panes[i];
        const char *n = new_name(file, P->name);
        if (n) snprintf(P->name, sizeof P->name, "%s", n);
        for (int k = keys ? 0 : N_PLACE_KEYS; k < (keys ? N_PLACE_KEYS : tabs ? N_PLACE : 0); k++)
            if (!strcmp(P->name, PLACE[k].name)) { P->tx = PLACE[k].x; P->ty = PLACE[k].y; P->w = PLACE[k].w; P->h = PLACE[k].h; }
        if (!strncmp(P->name, "P_key_patch_", 12)) P->vis = 0;
        if (tabs && strlen(P->name) == 12 && !strncmp(P->name + 1, "_ktpMode_", 9) && P->name[11] > '1') {
            P->vis = 0;
            P->w = P->h = 0;                                     /* its touch area as well */
            if (P->type == LP_BND) P->name[0] = 'x';
        }
    }
    for (int i = 0; i < L->nmats; i++) {                         /* animations name the materials like their panes */
        const char *n = new_name(file, L->base_mats[i].name);
        if (n) snprintf(L->base_mats[i].name, sizeof L->base_mats[i].name, "%s", n);
    }
    lyt_reset(L);
}

void lanim_unify(LAnim *A, const char *file) {
    if (!A->file) return;
    int s = 0, nsec = rd16(A->file + 0x10);
    u32 o = rd16(A->file + 6), ssz;
    for (const u8 *p; (p = next_pai1(A, &o, &s, nsec, &ssz));) {
        int nent = rd16(p + 0xE);
        const u8 *et = aat(A, p, rd32(p + 0x10), 4 * nent);
        for (int e = 0; et && e < nent; e++) {
            const u8 *E = aat(A, p, rd32(et + 4 * e), 20);
            char name[21];
            if (!E) continue;
            cpy_name(name, E, 20);
            const char *n = new_name(file, name);
            if (!n) continue;
            u8 *w = A->file + (E - A->file);
            memset(w, 0, 20);
            memcpy(w, n, strlen(n));                             /* never longer than 20 (RENAME) */
        }
    }
}

const char *larc_pick(const LArc *a, const char *const *stems) {
    for (int i = 0; stems[i]; i++) {
        char n[64];
        u32 sz;
        snprintf(n, sizeof n, "%s.bclyt", stems[i]);
        if (larc_get(a, n, &sz)) return stems[i];
    }
    return stems[0];
}

static float curve(const LAnim *A, const u8 *info, float frame) {
    u8 type = info[2];
    u16 n = rd16(info + 4);
    const u8 *k = aat(A, info, rd32(info + 8), n * (type != 2 ? 8u : 12u));
    if (!n || !k) return 0;
    if (type != 2) {  /* step: frame f32, value u16 */
        float v = rd16(k + 4);
        for (int i = 0; i < n; i++) if (frame < 0 || rdf(k + 8 * i) <= frame) v = rd16(k + 8 * i + 4);
        return v;
    }
    /* one key, or at / past the last key (NaN key frames included: a single key with frame NaN used to fall through to
     * the interpolation below and read a second key past the table) */
    if (n == 1 || frame < 0 || !(frame < rdf(k + 12 * (n - 1)))) return rdf(k + 12 * (n - 1) + 4);
    if (frame <= rdf(k)) return rdf(k + 4);
    int i = 0;
    while (i + 1 < n && rdf(k + 12 * (i + 1)) <= frame) i++;
    float f0 = rdf(k + 12 * i), v0 = rdf(k + 12 * i + 4), s0 = rdf(k + 12 * i + 8);
    float f1 = rdf(k + 12 * (i + 1)), v1 = rdf(k + 12 * (i + 1) + 4), s1 = rdf(k + 12 * (i + 1) + 8);
    float dt = f1 - f0;
    if (dt <= 0) return v1;
    float t = (frame - f0) / dt, t2 = t * t, t3 = t2 * t;
    return (2 * t3 - 3 * t2 + 1) * v0 + (-2 * t3 + 3 * t2) * v1 + (t3 - 2 * t2 + t) * s0 * dt + (t3 - t2) * s1 * dt;
}

static bool in_subtree(const Layout *L, int i, int root) {
    if (root < 0) return true;
    for (; i >= 0; i = L->panes[i].parent)
        if (i == root) return true;
    return false;
}
/* NaN -> 0: converting NaN (or anything out of range) to an integer is undefined, and curve values come from the file */
static u8 clamp8(float v) { return !(v > 0) ? 0 : v > 255 ? 255 : (u8)(v + 0.5f); }

/* Like lyt_anim, but for an entry named <x><rep> applies it to <x><own> instead (entries not ending in rep are skipped).
 * The stock key animations only name one representative key per key shape (Keytop_qwerty_cn_n0s1: P_key_00, P_key_01,
 * P_key_11 ...); the stock applet binds them to every key of that shape. */
int lanim_list(const LAnim *A, char (*out)[21], int max) {   /* pane/material entry names (duplicates possible) */
    if (!A->file) return 0;
    int n = 0, s = 0, nsec = rd16(A->file + 0x10);
    u32 o = rd16(A->file + 6), ssz;
    for (const u8 *p; (p = next_pai1(A, &o, &s, nsec, &ssz));) {
        int nent = rd16(p + 0xE);
        const u8 *et = aat(A, p, rd32(p + 0x10), 4 * nent);
        if (!et) continue;
        for (int e = 0; e < nent && n < max; e++) {
            const u8 *E = aat(A, p, rd32(et + 4 * e), 20);
            if (E) cpy_name(out[n++], E, 20);
        }
    }
    return n;
}
static void lyt_anim_impl(Layout *L, const LAnim *A, int root, float frame, const char *rep, const char *own);
void lyt_anim(Layout *L, const LAnim *A, int root, float frame) { lyt_anim_impl(L, A, root, frame, NULL, NULL); }
void lyt_anim_as(Layout *L, const LAnim *A, int root, float frame, const char *rep, const char *own) { lyt_anim_impl(L, A, root, frame, rep, own); }
static void lyt_anim_impl(Layout *L, const LAnim *A, int root, float frame, const char *rep, const char *own) {
    if (!A->file) return;
    int s = 0, nsec = rd16(A->file + 0x10);
    u32 o = rd16(A->file + 6), ssz;
    for (const u8 *p; (p = next_pai1(A, &o, &s, nsec, &ssz));) {
        int nent = rd16(p + 0xE);
        const u8 *et = aat(A, p, rd32(p + 0x10), 4 * nent);
        if (!et) continue;
        for (int e = 0; e < nent; e++) {
            const u8 *E = aat(A, p, rd32(et + 4 * e), 0x18);
            if (!E || !ain(A, E + 0x18, 4 * E[0x14])) continue;
            char name[21];
            cpy_name(name, E, 20);
            if (rep) {   /* remap <x><rep> -> <x><own> */
                size_t nl0 = strlen(name), rl = strlen(rep), ol = strlen(own);
                if (nl0 < rl || strcasecmp(name + nl0 - rl, rep) || nl0 - rl + ol > 20) continue;
                memcpy(name + nl0 - rl, own, ol + 1);
            }
            int ntag = E[0x14];
            bool ismat = E[0x15];
            int pi = -1, mi = -1;
            if (ismat) {
                mi = mat_find(L, name);
                if (mi < 0) continue;
                if (root >= 0) {  /* material must be used inside the subtree */
                    bool used = false;
                    for (int i = 0; i < L->npanes && !used; i++)
                        if (L->panes[i].mat == mi && in_subtree(L, i, root)) used = true;
                    if (!used) continue;
                }
            } else {
                pi = lyt_find(L, name);
                if (pi < 0 || !in_subtree(L, pi, root)) continue;
            }
            for (int t = 0; t < ntag; t++) {
                const u8 *T = aat(A, E, rd32(E + 0x18 + 4 * t), 8);
                if (!T || !ain(A, T + 8, 4 * T[4])) continue;
                int ninfo = T[4];
                for (int k = 0; k < ninfo; k++) {
                    const u8 *I = aat(A, T, rd32(T + 8 + 4 * k), 12);
                    if (!I) continue;
                    u8 idx = I[0], tg = I[1];
                    float v = curve(A, I, frame);
                    if (!ismat) {
                        LPane *P = &L->panes[pi];
                        if (!memcmp(T, "CLPA", 4)) {
                            float *f[10] = {&P->tx, &P->ty, NULL, NULL, NULL, NULL, &P->sx, &P->sy, &P->w, &P->h};
                            if (tg < 10 && f[tg]) *f[tg] = v;
                        } else if (!memcmp(T, "CLVC", 4)) {
                            if (tg < 16) P->vc[tg >> 2][tg & 3] = clamp8(v);
                            else if (tg == 16) P->alpha = clamp8(v);
                        } else if (!memcmp(T, "CLVI", 4)) P->vis = v != 0;
                    } else {
                        LMat *M = &L->mats[mi];
                        if (!memcmp(T, "CLMC", 4)) {
                            if (tg < 4) M->black[tg] = clamp8(v);
                            else if (tg < 8) M->white[tg - 4] = clamp8(v);
                        } else if (!memcmp(T, "CLTP", 4)) {
                            if (idx == 0 && v >= 0 && v < A->ntex) M->tex = A->tex[(int)v];   /* range first: (int) of NaN / 1e30 is UB */
                        } else if (!memcmp(T, "CLTS", 4)) {
                            if (tg < 5) M->tsrt[tg] = v;
                        }
                    }
                }
            }
        }
    }
}

/* ---------------- transforms ---------------- */
void lyt_update(Layout *L) {
    for (int i = 0; i < L->npanes; i++) {
        LPane *P = &L->panes[i];
        int pa = P->parent;
        int vis = L->ovis[i] >= 0 ? L->ovis[i] : P->vis;
        if (pa < 0) {
            L->gx[i] = P->tx; L->gy[i] = P->ty; L->gsx[i] = P->sx; L->gsy[i] = P->sy;
            L->ga[i] = P->alpha / 255.0f; L->gvis[i] = vis;
        } else {
            L->gx[i] = L->gx[pa] + L->gsx[pa] * P->tx;
            L->gy[i] = L->gy[pa] + L->gsy[pa] * P->ty;
            L->gsx[i] = L->gsx[pa] * P->sx;
            L->gsy[i] = L->gsy[pa] * P->sy;
            L->ga[i] = P->alpha / 255.0f * ((L->panes[pa].flags & 2) ? L->ga[pa] : 1.0f);
            L->gvis[i] = vis && L->gvis[pa];
        }
    }
}

/* local rect of a pane in layout units (y up), relative to its anchor */
static void local_rect(const LPane *P, float *l, float *t, float *r, float *b) {
    int ox = P->origin % 3, oy = P->origin / 3;
    *l = -ox * P->w / 2; *r = *l + P->w;
    *t = oy * P->h / 2; *b = *t - P->h;
}

/* screen coordinates (y down) of the 4 corners TL TR BL BR */
static void corners(const Layout *L, int i, float *x, float *y) {
    float l, t, r, b;
    local_rect(&L->panes[i], &l, &t, &r, &b);
    float lx[4] = {l, r, l, r}, ly[4] = {t, t, b, b};
    for (int k = 0; k < 4; k++) {
        x[k] = 160 + L->gx[i] + L->gsx[i] * lx[k];
        y[k] = 120 - (L->gy[i] + L->gsy[i] * ly[k]);
    }
}

void lyt_rect(const Layout *L, int i, float *x0, float *y0, float *x1, float *y1) {
    float x[4], y[4];
    corners(L, i, x, y);
    *x0 = fminf(x[0], x[3]); *x1 = fmaxf(x[0], x[3]);
    *y0 = fminf(y[0], y[3]); *y1 = fmaxf(y[0], y[3]);
}

int lyt_hit(const Layout *L, const char *prefix, float px, float py) {
    size_t n = strlen(prefix);
    for (int i = 0; i < L->npanes; i++) {
        if (L->panes[i].type != LP_BND || strncmp(L->panes[i].name, prefix, n)) continue;
        if (!L->gvis[i] && L->ovis[i] != 1) continue;
        /* a bounding pane B_xxx belongs to the visual N_xxx / P_xxx: skip it when that one is hidden */
        char vn[24];
        snprintf(vn, sizeof vn, "N_%s", L->panes[i].name + 2);
        int v = -1;
        for (int k = 0; k < L->npanes && v < 0; k++) if (!strcasecmp(L->panes[k].name, vn)) v = k;
        if (v < 0) {
            snprintf(vn, sizeof vn, "P_%s", L->panes[i].name + 2);
            for (int k = 0; k < L->npanes && v < 0; k++) if (!strcasecmp(L->panes[k].name, vn)) v = k;
        }
        if (v >= 0 && !L->gvis[v]) continue;
        float x0, y0, x1, y1;
        lyt_rect(L, i, &x0, &y0, &x1, &y1);
        if (px >= x0 && px < x1 && py >= y0 && py < y1) return i;
    }
    return -1;
}

/* ---------------- drawing ---------------- */
static DVLB_s *dvlb;
static shaderProgram_s prog;
static int u_proj;
static C3D_Mtx proj;

void lyt_init_gfx(void) {
    dvlb = DVLB_ParseFile((u32 *)lyt_shbin, lyt_shbin_size);
    shaderProgramInit(&prog);
    shaderProgramSetVsh(&prog, &dvlb->DVLE[0]);
    u_proj = shaderInstanceGetUniformLocation(prog.vertexShader, "projection");
    Mtx_OrthoTilt(&proj, 0.0f, 320.0f, 240.0f, 0.0f, -1.0f, 1.0f, true);
}

void lyt_begin(void) {
    C2D_Flush();
    C3D_BindProgram(&prog);
    C3D_AttrInfo *ai = C3D_GetAttrInfo();
    AttrInfo_Init(ai);
    AttrInfo_AddLoader(ai, 0, GPU_FLOAT, 3);
    AttrInfo_AddLoader(ai, 1, GPU_FLOAT, 2);
    AttrInfo_AddLoader(ai, 2, GPU_FLOAT, 4);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER, u_proj, &proj);
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA, GPU_ONE, GPU_ONE_MINUS_SRC_ALPHA);
    for (int i = 3; i < 6; i++) C3D_TexEnvInit(C3D_GetTexEnv(i));
}

/* open / close animation: everything the layout pipeline draws moves dy pixels down (0 = normal) */
void lyt_set_offset(float dy) {
    Mtx_OrthoTilt(&proj, 0.0f, 320.0f, 240.0f - dy, -dy, -1.0f, 1.0f, true);
}

void lyt_end(void) {
    for (int i = 0; i < 6; i++) C3D_TexEnvInit(C3D_GetTexEnv(i));
    C3D_TexEnvBufUpdate(C3D_Both, 0);
    C2D_Prepare();
}

static u32 rgba(const u8 *c) { return c[0] | c[1] << 8 | c[2] << 16 | (u32)c[3] << 24; }

/* material TEV: out = lerp(black, white, tex) * vertex colour */
static void set_material(const LMat *M, const u8 *forced_white) {
    bool tex = M && M->tex >= 0 && texs[M->tex].ok;
    const u8 *white = forced_white ? forced_white : (M ? M->white : (const u8 *)"\xff\xff\xff\xff");
    const u8 *black = M ? M->black : (const u8 *)"\0\0\0\0";
    C3D_TexEnv *e0 = C3D_GetTexEnv(0), *e1 = C3D_GetTexEnv(1), *e2 = C3D_GetTexEnv(2);
    C3D_TexEnvInit(e0);
    C3D_TexEnvInit(e1);
    C3D_TexEnvInit(e2);
    if (tex) {
        C3D_Tex *t = &texs[M->tex].tex;
        static const GPU_TEXTURE_WRAP_PARAM W[4] = {GPU_CLAMP_TO_EDGE, GPU_REPEAT, GPU_MIRRORED_REPEAT, GPU_CLAMP_TO_EDGE};
        C3D_TexSetWrap(t, W[M->wrap_s], W[M->wrap_t]);
        C3D_TexBind(0, t);
        C3D_TexEnvSrc(e0, C3D_Both, GPU_TEXTURE0, 0, 0);
        C3D_TexEnvFunc(e0, C3D_Both, GPU_REPLACE);
        C3D_TexEnvBufColor(rgba(black));
        C3D_TexEnvSrc(e1, C3D_Both, GPU_CONSTANT, GPU_PREVIOUS_BUFFER, GPU_PREVIOUS);
        C3D_TexEnvFunc(e1, C3D_Both, GPU_INTERPOLATE);
        C3D_TexEnvColor(e1, rgba(white));
    } else {
        C3D_TexBind(0, NULL);
        C3D_TexEnvSrc(e0, C3D_Both, GPU_CONSTANT, 0, 0);
        C3D_TexEnvFunc(e0, C3D_Both, GPU_REPLACE);
        C3D_TexEnvColor(e0, rgba(white));
        C3D_TexEnvSrc(e1, C3D_Both, GPU_PREVIOUS, 0, 0);
        C3D_TexEnvFunc(e1, C3D_Both, GPU_REPLACE);
    }
    C3D_TexEnvSrc(e2, C3D_Both, GPU_PREVIOUS, GPU_PRIMARY_COLOR, 0);
    C3D_TexEnvFunc(e2, C3D_Both, GPU_MODULATE);
}

/* uv in image space (0..1 over the image) -> texture space */
static void tex_uv(const LMat *M, float u, float v, float *s, float *t) {
    if (M) {
        float cu = (u - 0.5f) * M->tsrt[3], cv = (v - 0.5f) * M->tsrt[4];
        if (M->tsrt[2] != 0) {   /* only the shade along the top of the symbol page number (90 degrees) */
            float r = M->tsrt[2] * 0.017453293f, sn = sinf(r), cs = cosf(r), t = cu * cs - cv * sn;
            cv = cu * sn + cv * cs;
            cu = t;
        }
        u = cu + 0.5f + M->tsrt[0];
        v = cv + 0.5f - M->tsrt[1];
    }
    float sw = 1, sh = 1;
    if (M && M->tex >= 0 && texs[M->tex].ok) {
        sw = (float)texs[M->tex].w / texs[M->tex].tex.width;
        sh = (float)texs[M->tex].h / texs[M->tex].tex.height;
    }
    *s = u * sw;
    *t = 1.0f - v * sh;
}

static void quad(const float *x, const float *y, const float *uv, const u8 (*vc)[4], float alpha, const LMat *M) {
    static const int order[4] = {0, 2, 1, 3}; /* TL BL TR BR strip */
    C3D_ImmDrawBegin(GPU_TRIANGLE_STRIP);
    for (int j = 0; j < 4; j++) {
        int k = order[j];
        float s, t;
        tex_uv(M, uv[2 * k], uv[2 * k + 1], &s, &t);
        C3D_ImmSendAttrib(x[k], y[k], 0.5f, 1.0f);
        C3D_ImmSendAttrib(s, t, 0, 0);
        C3D_ImmSendAttrib(vc[k][0] / 255.0f, vc[k][1] / 255.0f, vc[k][2] / 255.0f, vc[k][3] / 255.0f * alpha);
    }
    C3D_ImmDrawEnd();
}

void lyt_draw_quad(float x0, float y0, float x1, float y1, u32 c) {
    u8 col[4] = {c & 0xFF, (c >> 8) & 0xFF, (c >> 16) & 0xFF, c >> 24};
    u8 vc[4][4];
    for (int k = 0; k < 4; k++) memcpy(vc[k], col, 4);
    float x[4] = {x0, x1, x0, x1}, y[4] = {y0, y0, y1, y1}, uv[8] = {0, 0, 1, 0, 0, 1, 1, 1};
    set_material(NULL, NULL);
    quad(x, y, uv, (const u8(*)[4])vc, 1, NULL);
}

static void draw_window(const Layout *L, int i) {
    const LPane *P = &L->panes[i];
    float x[4], y[4];
    corners(L, i, x, y);
    float a = L->ga[i];
    float uv0[8] = {0, 0, 1, 0, 0, 1, 1, 1};
    /* content: only the area inside the frame (inflation is 0 in these files). Over the whole window it showed as a green line
     * with square corners around the keyboard board, which the stock one does not have (pixel comparison). */
    if (P->cmat >= 0) {
        const LMat *FM = P->nframes && P->fmat[0] >= 0 ? &L->mats[P->fmat[0]] : NULL;
        if (FM && FM->tex >= 0 && texs[FM->tex].ok) {
            float iw = texs[FM->tex].w, ih = texs[FM->tex].h;
            if (x[1] - x[0] > 2 * iw && y[2] - y[0] > 2 * ih) {
                x[0] += iw; x[2] += iw; x[1] -= iw; x[3] -= iw;
                y[0] += ih; y[1] += ih; y[2] -= ih; y[3] -= ih;
            }
        }
        set_material(&L->mats[P->cmat], NULL);
        bool hasuv = P->cuv[2] || P->cuv[5];
        quad(x, y, hasuv ? P->cuv : uv0, (const u8(*)[4])P->cvc, a, &L->mats[P->cmat]);
    }
    if (!P->nframes || P->fmat[0] < 0) return;
    const LMat *F = &L->mats[P->fmat[0]];
    if (F->tex < 0 || !texs[F->tex].ok) return;
    corners(L, i, x, y);
    float fw = texs[F->tex].w, fh = texs[F->tex].h;
    float X0 = fminf(x[0], x[3]), X1 = fmaxf(x[0], x[3]), Y0 = fminf(y[0], y[3]), Y1 = fmaxf(y[0], y[3]);
    float W = X1 - X0, H = Y1 - Y0;
    u8 white[4][4];
    memset(white, 255, sizeof white);
    if (P->nframes == 1) {
        set_material(F, NULL);
        float ru = (W - fw) / fw, rv = (H - fh) / fh;
        { float qx[4] = {X0, X1 - fw, X0, X1 - fw}, qy[4] = {Y0, Y0, Y0 + fh, Y0 + fh}, u[8] = {0, 0, ru, 0, 0, 1, ru, 1}; quad(qx, qy, u, (const u8(*)[4])white, a, F); }
        { float qx[4] = {X1 - fw, X1, X1 - fw, X1}, qy[4] = {Y0, Y0, Y1 - fh, Y1 - fh}, u[8] = {1, 0, 0, 0, 1, rv, 0, rv}; quad(qx, qy, u, (const u8(*)[4])white, a, F); }
        { float qx[4] = {X0 + fw, X1, X0 + fw, X1}, qy[4] = {Y1 - fh, Y1 - fh, Y1, Y1}, u[8] = {ru, 1, 0, 1, ru, 0, 0, 0}; quad(qx, qy, u, (const u8(*)[4])white, a, F); }
        { float qx[4] = {X0, X0 + fw, X0, X0 + fw}, qy[4] = {Y0 + fh, Y0 + fh, Y1, Y1}, u[8] = {0, rv, 1, rv, 0, 0, 1, 0}; quad(qx, qy, u, (const u8(*)[4])white, a, F); }
    } else {
        /* 4+ frames: corners from their own textures, edges stretched from the corner edge texels */
        for (int k = 0; k < 4; k++) {
            const LMat *M = &L->mats[P->fmat[k] >= 0 ? P->fmat[k] : P->fmat[0]];
            set_material(M, NULL);
            float cw = M->tex >= 0 ? texs[M->tex].w : fw, ch = M->tex >= 0 ? texs[M->tex].h : fh;
            float qx0 = (k & 1) ? X1 - cw : X0, qy0 = (k & 2) ? Y1 - ch : Y0;
            float qx[4] = {qx0, qx0 + cw, qx0, qx0 + cw}, qy[4] = {qy0, qy0, qy0 + ch, qy0 + ch};
            quad(qx, qy, uv0, (const u8(*)[4])white, a, M);
        }
    }
}

void lyt_draw(Layout *L, lyt_text_fn text) {
    lyt_update(L);
    lyt_begin();
    for (int i = 0; i < L->npanes; i++) {
        if (!L->gvis[i] || L->ga[i] <= 0) continue;
        LPane *P = &L->panes[i];
        if (P->type == LP_PIC) {
            float x[4], y[4];
            corners(L, i, x, y);
            const LMat *M = P->mat >= 0 ? &L->mats[P->mat] : NULL;
            set_material(M, NULL);
            quad(x, y, P->uv, (const u8(*)[4])P->vc, L->ga[i], M);
        } else if (P->type == LP_WND) draw_window(L, i);
    }
    lyt_end();
    if (!text) return;
    for (int i = 0; i < L->npanes; i++) {
        LPane *P = &L->panes[i];
        if (P->type != LP_TXT || !L->gvis[i] || L->ga[i] <= 0) continue;
        const u16 *s = L->otext[i] ? L->otext[i] : P->text;
        u16 n = L->otext[i] ? L->olen[i] : P->text_len;
        if (!s || !n) continue;
        const LMat *M = P->mat >= 0 ? &L->mats[P->mat] : NULL;
        u8 c[4] = {40, 40, 40, 255};
        if (M) memcpy(c, M->white, 4);
        for (int k = 0; k < 4; k++) c[k] = c[k] * P->fcol[0][k] / 255;
        c[3] = (u8)(c[3] * L->ga[i]);
        float sx = fabsf(L->gsx[i]), sy = fabsf(L->gsy[i]);
        float w = text(0, 0, P->fw * sx, P->fh * sy, s, n, rgba(c), true);
        float h = P->fh * sy;
        float x0, y0, x1, y1;
        lyt_rect(L, i, &x0, &y0, &x1, &y1);
        int hx = P->tpos % 3, vy = P->tpos / 3;
        float tx = hx == 0 ? x0 : hx == 1 ? floorf((x0 + x1 - w) / 2) : x1 - w;   /* stock: centred text starts on a whole pixel, */
        float ty = (vy == 0 ? y0 : vy == 1 ? floorf((y0 + y1 - h) / 2) : y1 - h);   /* rounded down in both directions */
        if (h != floorf(h)) {   /* 16 x 19.2 text (bottom buttons, dialogs): stock has the glyph cell's top, 4/30 of the height down, on a whole pixel */
            float cell = h * 4 / 30;
            ty = floorf((y0 + y1 - h) / 2 + cell) - cell;
        }
        text(tx, ty, P->fw * sx, P->fh * sy, s, n, rgba(c), false);
    }
}
