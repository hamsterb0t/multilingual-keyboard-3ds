/* Extra system fonts through an SD cache + glyph atlas (see xfont.h). */
#include "xfont.h"
#include "xfcheck.h"
#include "xfpix.h"
#include <malloc.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

void (*xf_log)(const char *fmt, ...);
#define LOG(...) do { if (xf_log) xf_log(__VA_ARGS__); } while (0)

static const u32 TID_LO[XF_N] = {0x00014002, 0x00014102, 0x00014202, 0x00014302};
static const char *const NAME[XF_N] = {"cbf_std", "cbf_zh-Hans-CN", "cbf_ko-Hang-KR", "cbf_zh-Hant-TW"};
/* the stock fonts that the FontSwap app keeps on the SD: ready to use, also if the console
 * does not have the font title itself */
static const char *const SD_FONT[XF_N] = {"std", "cn", "kr", "tw"};
#define CACHE_DIR "sdmc:/3ds/ukbd/cache"
/* the console's Korean font as 3DS KOR Feature Unlock keeps it (copied with GodMode9), still packed */
#define KR_COPY "sdmc:/3ds/kor-feature-unlock/source/0004009B00014202/cbf_ko-Hang-KR.bcfnt.lz"

typedef struct {
    int state;
    FILE *fp;
    u8 *hdr, *tab;      /* file [0, sheet data) and [tables, EOF): CFNT/FINF/TGLP and CWDH/CMAP */
    u32 hdr_len, tab_off, tab_len, sheet_off;
    CFNT_s *cf;
    TGLP_s *tg;
    u8 *rd;             /* tile rows read for one glyph */
    u32 rd_cap;
} XFont;
static XFont X[XF_N];
static int sysf = XF_STD, ownf = XF_STD;

static void *xalloc(size_t n) { void *p = linearAlloc(n); return p ? p : malloc(n); }
static void xfree(void *p) {
    if (!p) return;
    if (linearGetSize(p)) linearFree(p); else free(p);
}

int xf_system(void) { return sysf; }
int xf_own(void) { return ownf; }
int xf_state(int f) { return f >= 0 && f < XF_N ? X[f].state : -1; }
FINF_s *xf_info(int f) { return f >= 0 && f < XF_N && X[f].state == 1 ? &X[f].cf->finf : NULL; }

/* FontSwap may have put another font into the shared block for the running game, e.g. the Korean one on a
 * US console. It notes the name at 0x40 of the block ("FSWP" + "kr"; the CFNT is at 0x80). A mixed font has gaps, so
 * then every stock font counts as an extra one (-1). */
int xf_shared_is(const char *tag, int own) {
    if (memcmp(tag, "FSWP", 4)) return own;
    for (int f = 0; f < XF_N; f++) if (!strncmp(tag + 4, SD_FONT[f], 16)) return f;
    return -1;
}

void xf_init(u8 region) {
    sysf = ownf = region == CFG_REGION_CHN ? XF_CN : region == CFG_REGION_KOR ? XF_KR : region == CFG_REGION_TWN ? XF_TW : XF_STD;
    if (R_SUCCEEDED(fontEnsureMapped())) sysf = xf_shared_is((const char *)fontGetSystemFont() - 0x40, sysf);
}

static void cache_path(int f, char *p, size_t n, bool tmp) { snprintf(p, n, CACHE_DIR "/%s.bcfnt%s", NAME[f], tmp ? ".tmp" : ""); }

/* ---- streaming LZ11 (NAND .bcfnt.lz -> SD .bcfnt); 4 KB window kept in a 64 KB ring ---- */
typedef struct { FILE *fp; u8 *b; u32 n, i; bool eof; } In;
static int in_byte(In *in) {
    if (in->i == in->n) {
        in->n = fread(in->b, 1, 0x8000, in->fp);
        in->i = 0;
        if (!in->n) { in->eof = true; return 0; }
    }
    return in->b[in->i++];
}

static u32 in_u32(In *in) { u32 v = 0; for (int i = 0; i < 4; i++) v |= (u32)in_byte(in) << 8 * i; return v; }

/* copy: from KR_COPY instead of the console's own title */
static bool build_from(int f, bool copy) {
    char path[96], tmp[96], src[64];
    cache_path(f, path, sizeof path, false);
    cache_path(f, tmp, sizeof tmp, true);
    mkdir("sdmc:/3ds", 0777);
    mkdir("sdmc:/3ds/ukbd", 0777);
    mkdir(CACHE_DIR, 0777);
    Result rc = copy ? 0 : romfsMountFromTitle(0x0004009B00000000ULL | TID_LO[f], MEDIATYPE_NAND, "xfnt");
    if (R_FAILED(rc)) { LOG("xf_build %d: mount %08lx", f, rc); return false; }
    snprintf(src, sizeof src, "xfnt:/%s.bcfnt.lz", NAME[f]);
    bool ok = false;
    FILE *fi = fopen(copy ? KR_COPY : src, "rb"), *fo = NULL;
    u8 *ring = malloc(0x10000), *ib = malloc(0x8000);
    if (!fi || !ring || !ib || !(fo = fopen(tmp, "wb"))) { LOG("xf_build %d: open %p %p", f, fi, fo); goto done; }
    In in = {fi, ib, 0, 0, false};
    u32 h = in_u32(&in), size = h >> 8, pos = 0;
    if (h == 0x544E4643) {   /* "CFNT": a font that somebody installed without packing it */
        if (fwrite(&h, 1, 4, fo) != 4) goto done;
        for (u32 n = in.n - in.i; n; n = fread(ib, 1, 0x8000, fi)) if (fwrite(ib + in.i, 1, n, fo) != n) goto done; else in.i = 0;
        ok = !ferror(fi) && fflush(fo) == 0;
        goto done;
    }
    if ((h & 0xFF) != 0x11) goto done;
    if (!size) size = in_u32(&in);
    if (in.eof || !size || size > 0x2000000) goto done;
#define PUT(v) do { ring[pos & 0xFFFF] = (v); pos++; if (!(pos & 0xFFFF) && fwrite(ring, 1, 0x10000, fo) != 0x10000) goto done; } while (0)
    while (pos < size && !in.eof) {
        int flags = in_byte(&in);
        if (in.eof) goto done;
        for (int k = 0; k < 8 && pos < size && !in.eof; k++, flags <<= 1) {
            if (!(flags & 0x80)) {
                u8 lit = (u8)in_byte(&in);
                if (in.eof) goto done;
                PUT(lit);
                continue;
            }
            u32 b0 = in_byte(&in), b1 = in_byte(&in), len, disp;
            switch (b0 >> 4) {
            case 0: { u32 b2 = in_byte(&in); len = ((b0 & 15) << 4 | b1 >> 4) + 0x11; disp = ((b1 & 15) << 8 | b2) + 1; break; }
            case 1: { u32 b2 = in_byte(&in), b3 = in_byte(&in);
                      len = ((b0 & 15) << 12 | b1 << 4 | b2 >> 4) + 0x111; disp = ((b2 & 15) << 8 | b3) + 1; break; }
            default: len = (b0 >> 4) + 1; disp = ((b0 & 15) << 8 | b1) + 1; break;
            }
            if (in.eof || disp > pos) goto done;
            while (len-- && pos < size) PUT(ring[(pos - disp) & 0xFFFF]);
        }
    }
#undef PUT
    if (pos != size) { LOG("xf_build %d: short %lu/%lu", f, pos, size); goto done; }
    if ((pos & 0xFFFF) && fwrite(ring, 1, pos & 0xFFFF, fo) != (pos & 0xFFFF)) goto done;   /* SD full: no half cache */
    ok = fflush(fo) == 0;
done:
    if (fo) fclose(fo);
    if (fi) fclose(fi);
    free(ring);
    free(ib);
    if (!copy) romfsUnmount("xfnt");
    if (ok) { remove(path); ok = rename(tmp, path) == 0; }
    else remove(tmp);
    LOG("xf_build %d (%s): %d", f, NAME[f], ok);
    return ok;
}

/* not every console has all four fonts */
bool xf_build(int f) { return build_from(f, false) || (f == XF_KR && build_from(f, true)); }

bool xf_cached(int f) {
    char path[96];
    cache_path(f, path, sizeof path, false);
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    u8 h[16];
    bool ok = fread(h, 1, 16, fp) == 16 && !memcmp(h, "CFNT", 4) && !fseek(fp, 0, SEEK_END) && ftell(fp) == (long)*(u32 *)(h + 12);
    fclose(fp);
    return ok;
}
static void xf_clear_atlas(int f);
void xf_forget(int f) {
    if (f < 0 || f >= XF_N) return;
    XFont *x = &X[f];
    if (x->fp) fclose(x->fp);
    xfree(x->hdr);
    xfree(x->tab);
    free(x->rd);
    memset(x, 0, sizeof *x);
    xf_clear_atlas(f);
    char path[96];
    cache_path(f, path, sizeof path, false);
    remove(path);
}

/* ---- open: keep only header + tables, fix the file offsets into pointers ---- */
/* file offset `off` of a block of `need` bytes (the 8-byte section header sits before it) -> pointer into our copy */
static void *reloc(XFont *x, u32 off, u32 need) {
    if (xfc_fits(off, need, 8, 0, x->hdr_len)) return x->hdr + off;
    if (xfc_fits(off, need, 0, x->tab_off, x->tab_len)) return x->tab + (off - x->tab_off);
    return NULL;
}

/* xfcheck.h sizes are the file layout; libctru's structs must match it (32-bit pointers on the 3DS) */
_Static_assert(sizeof(charWidthInfo_s) == XFC_CWDH_ITEM, "charWidthInfo_s layout");
_Static_assert(offsetof(CWDH_s, widths) == XFC_CWDH_HDR, "CWDH_s layout");
_Static_assert(offsetof(CMAP_s, indexTable) == XFC_CMAP_HDR && offsetof(CMAP_s, scanEntries) == XFC_CMAP_HDR + 2, "CMAP_s layout");

/* a whole CWDH / CMAP block (header and every entry libctru may index) at file offset off, or NULL */
static CWDH_s *reloc_cwdh(XFont *x, u32 off) {
    CWDH_s *c = reloc(x, off, sizeof(CWDH_s));
    u32 n = c ? xfc_cwdh_bytes(c->startIndex, c->endIndex) : 0;
    return n && reloc(x, off, n) ? c : NULL;
}
static CMAP_s *reloc_cmap(XFont *x, u32 off) {
    CMAP_s *c = reloc(x, off, sizeof(CMAP_s));    /* >= header + 2: nScanEntries is inside */
    u32 n = c ? xfc_cmap_bytes(c->codeBegin, c->codeEnd, c->mappingMethod, c->nScanEntries) : 0;
    return n && reloc(x, off, n) ? c : NULL;
}

static bool open_cache(int f, bool sd) {
    XFont *x = &X[f];
    char path[96];
    if (sd) snprintf(path, sizeof path, "sdmc:/3ds/fontswap/fonts/%s.bcfnt", SD_FONT[f]);
    else cache_path(f, path, sizeof path, false);
    FILE *fp = fopen(path, "rb");
    if (!fp) return false;
    u8 h[0x40];
    fseek(fp, 0, SEEK_END);
    long fsz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    u32 tglp, sheet_off, sheet_size;
    u16 nsheets;
    if (fsz < (long)sizeof h || fread(h, 1, sizeof h, fp) != sizeof h || memcmp(h, "CFNT", 4) || *(u32 *)(h + 0x0C) != (u32)fsz) goto bad;
    tglp = *(u32 *)(h + 0x24);
    if (tglp < 0x20 || (long)tglp > fsz - 24 || tglp & 3) goto bad;
    {
        u8 t[24];
        fseek(fp, tglp, SEEK_SET);
        if (fread(t, 1, 24, fp) != 24) goto bad;
        sheet_size = *(u32 *)(t + 4);
        nsheets = *(u16 *)(t + 8);
        sheet_off = *(u32 *)(t + 20);
    }
    {
        u64 tab_off = (u64)sheet_off + (u64)nsheets * sheet_size;
        if (!nsheets || !sheet_size || sheet_off < tglp + 24 || sheet_off > 0x40000 || tab_off > (u64)fsz) goto bad;   /* the tables may also be in front of the pictures */
        x->hdr_len = sheet_off;
        x->tab_off = (u32)tab_off;
        x->tab_len = fsz - x->tab_off;
        if (x->tab_len > 0x40000) goto bad;
    }
    x->hdr = xalloc(x->hdr_len);
    x->tab = xalloc(x->tab_len + 4);
    if (!x->hdr || !x->tab) goto bad;
    fseek(fp, 0, SEEK_SET);
    if (fread(x->hdr, 1, x->hdr_len, fp) != x->hdr_len) goto bad;
    fseek(fp, x->tab_off, SEEK_SET);
    if (fread(x->tab, 1, x->tab_len, fp) != x->tab_len) goto bad;
    x->cf = (CFNT_s *)x->hdr;
    FINF_s *fi = &x->cf->finf;
    u32 cw = (u32)fi->cwdh, cm = (u32)fi->cmap;
    fi->tglp = reloc(x, tglp, sizeof(TGLP_s));
    if (!fi->tglp) goto bad;
    x->tg = fi->tglp;
    x->tg->sheetData = NULL;
    if (x->tg->sheetFmt >= sizeof XFP_BPP || !x->tg->cellWidth || !x->tg->cellHeight || x->tg->cellWidth > XFP_CELL || x->tg->cellHeight > XFP_CELL || x->tg->sheetWidth > 1024 || x->tg->sheetHeight > 1024 || x->tg->sheetWidth & 7 ||
        !xfc_tglp_ok(x->tg->nRows, x->tg->nLines) || !x->tg->sheetWidth || !x->tg->sheetHeight || x->tg->nSheets != nsheets || x->tg->sheetSize != sheet_size ||
        (u32)(x->tg->sheetWidth >> 3) * 8 * XFP_BPP[x->tg->sheetFmt] * ((x->tg->sheetHeight + 7) >> 3) > sheet_size) goto bad;
    /* section chains: every block, with all the entries libctru may index, must lie inside our copy; a block that does
     * not, or a corrupt (cyclic) chain, rejects the cache (xf_open then deletes and rebuilds it) */
    if (!(fi->cwdh = reloc_cwdh(x, cw))) goto bad;
    int guard = 0;
    for (CWDH_s *c = fi->cwdh; c; c = c->next) {
        u32 n = (u32)c->next;
        c->next = NULL;
        if (n && (++guard >= 512 || !(c->next = reloc_cwdh(x, n)))) goto bad;
    }
    if (!(fi->cmap = reloc_cmap(x, cm))) goto bad;
    guard = 0;
    for (CMAP_s *c = fi->cmap; c; c = c->next) {
        u32 n = (u32)c->next;
        c->next = NULL;
        if (n && (++guard >= 512 || !(c->next = reloc_cmap(x, n)))) goto bad;
    }
    x->sheet_off = sheet_off;
    x->fp = fp;
    LOG("xf open %d: sheets %d x %lu, %dx%d base %d, tables %lu B", f, nsheets, sheet_size, x->tg->cellWidth, x->tg->cellHeight,
        x->tg->baselinePos, x->tab_len);
    return true;
bad:
    LOG("xf open %d: bad cache", f);
    fclose(fp);
    xfree(x->hdr);
    xfree(x->tab);
    x->hdr = x->tab = NULL;
    return false;
}

static bool xf_open(int f) {
    XFont *x = &X[f];
    if (x->state) return x->state == 1;
    x->state = -1;
    if (f == sysf) return false;
    if (!open_cache(f, false)) {
        char path[96];
        cache_path(f, path, sizeof path, false);
        remove(path);
        if (!open_cache(f, true) && (!xf_build(f) || !open_cache(f, false))) return false;   /* building takes seconds */
    }
    x->state = 1;
    return true;
}

bool xf_usable(int f) {
    XFont *x = &X[f];
    if (x->state == 1) return true;
    if (!open_cache(f, false) && !open_cache(f, true)) return false;
    fclose(x->fp);
    xfree(x->hdr);
    xfree(x->tab);
    memset(x, 0, sizeof *x);
    return true;
}

int xf_glyph(int f, u16 c) {
    if (f < 0 || f >= XF_N || !xf_open(f)) return -1;
    int g = fontGlyphIndexFromCodePoint(X[f].cf, c);
    return g == X[f].cf->finf.alterCharIndex ? -1 : g;
}

/* ---- glyph atlas: 512x512 A4, fixed 26x32 slots, oldest-use replacement (never one used this frame) ---- */
#define AW 512
#define AH 512
#define SW 26
#define SH 32
#define NCOL (AW / SW)
#define NSLOT (NCOL * (AH / SH))
static C3D_Tex atlas;
static bool atlas_ok;
static struct { u32 key, used; u8 w, h; float kx, ky; } slot[NSLOT];   /* kx, ky: how much larger the letter really is */
static u32 frame_no = 1;

void xf_frame(void) { frame_no++; }
static void xf_clear_atlas(int f) {
    for (int i = 0; i < NSLOT; i++) if ((slot[i].key >> 16) == (u32)(f + 1)) slot[i].key = 0;
}

static inline void a4_set(u8 *b, u32 i, u32 v) { b[i >> 1] = i & 1 ? (b[i >> 1] & 15) | v << 4 : (b[i >> 1] & 0xF0) | v; }

/* copy glyph g of font f into an atlas slot; returns slot index or -1 */
static int atlas_put(int f, int g) {
    XFont *x = &X[f];
    if (!atlas_ok) {
        if (!C3D_TexInit(&atlas, AW, AH, GPU_A4)) return -1;
        memset(atlas.data, 0, AW * AH / 2);
        C3D_TexSetFilter(&atlas, GPU_LINEAR, GPU_LINEAR);
        atlas_ok = true;
    }
    int s = -1;
    for (int i = 0; i < NSLOT; i++) {
        if (!slot[i].key) { s = i; break; }
        if (slot[i].used != frame_no && (s < 0 || slot[i].used < slot[s].used)) s = i;
    }
    if (s < 0) return -1;
    fontGlyphPos_s p;
    fontCalcGlyphPos(&p, x->cf, g, 0, 1.0f, 1.0f);
    TGLP_s *t = x->tg;
    int gx = (int)(p.texcoord.left * t->sheetWidth + 0.5f), gw = (int)((p.texcoord.right - p.texcoord.left) * t->sheetWidth + 0.5f);
    /* memory row 0 of a PICA texture is its top (t = 1): rows [r0, r1) = texcoord top..bottom */
    int r0 = (int)((1.0f - p.texcoord.top) * t->sheetHeight + 0.5f), r1 = (int)((1.0f - p.texcoord.bottom) * t->sheetHeight + 0.5f);
    if (p.sheetIndex < 0 || p.sheetIndex >= t->nSheets || gx < 0 || gw <= 0 || gx + gw > t->sheetWidth || r0 < 0 ||
        r1 > t->sheetHeight || r1 <= r0) return -1;
    u32 rowb = (t->sheetWidth >> 3) * 8 * XFP_BPP[t->sheetFmt], w = xfp_fit(gw, SW - 1), h = xfp_fit(r1 - r0, SH - 1), tr0 = r0 >> 3, tr1 = (r1 - 1) >> 3, need = (tr1 - tr0 + 1) * rowb;
    if (need > x->rd_cap) {
        free(x->rd);
        x->rd = malloc(need);
        x->rd_cap = x->rd ? need : 0;
        if (!x->rd) return -1;
    }
    if (fseek(x->fp, x->sheet_off + p.sheetIndex * t->sheetSize + tr0 * rowb, SEEK_SET) || fread(x->rd, 1, need, x->fp) != need) return -1;
    u32 ax = (s % NCOL) * SW, ay = (s / NCOL) * SH;
    u8 *dst = atlas.data;
    for (u32 yy = 0; yy < SH; yy++)
        for (u32 xx = 0; xx < SW; xx++) a4_set(dst, xfp_idx(ax + xx, ay + yy, AW), 0);
    for (u32 yy = 0; yy < h; yy++)
        for (u32 xx = 0; xx < w; xx++)
            a4_set(dst, xfp_idx(ax + xx, ay + yy, AW), xfp_at(x->rd, t->sheetFmt, t->sheetWidth, gx, r0 - tr0 * 8, gw, r1 - r0, w, h, xx, yy));
    C3D_TexFlush(&atlas);
#ifdef UKBD_DEBUGLOG
    { u32 nz = 0, wz = 0; for (u32 i = 0; i < need; i++) nz += x->rd[i] != 0;
      for (u32 yy = 0; yy < SH; yy++) for (u32 xx = 0; xx < SW; xx++) wz += xfp_get(dst, GPU_A4, xfp_idx(ax + xx, ay + yy, AW)) != 0;
      LOG("written %lu px, data %p fmt %d", wz, atlas.data, atlas.fmt);
      LOG("atlas %d: f%d g%d sheet %d gx %d gw %d r %d-%d nz %lu/%lu", s, f, g, p.sheetIndex, gx, gw, r0, r1, nz, need); }
#endif
    slot[s].key = (u32)(f + 1) << 16 | g;
    slot[s].w = w;
    slot[s].h = h;
    slot[s].kx = (float)gw / w;
    slot[s].ky = (float)(r1 - r0) / h;
    return s;
}

float xf_draw(int f, int g, float x, float y, float sx, float sy, float sys_base, u32 col, bool measure) {
    if (f < 0 || f >= XF_N || g < 0 || X[f].state != 1) return 0;
    XFont *xf = &X[f];
    charWidthInfo_s *cw = fontGetCharWidthInfo(xf->cf, g);
    float adv = cw->charWidth * sx;
    if (measure) return adv;
    u32 key = (u32)(f + 1) << 16 | g;
    int s = -1;
    for (int i = 0; i < NSLOT; i++) if (slot[i].key == key) { s = i; break; }
    if (s < 0 && (s = atlas_put(f, g)) < 0) return adv;
    slot[s].used = frame_no;
    u32 ax = (s % NCOL) * SW, ay = (s / NCOL) * SH;
    Tex3DS_SubTexture sub = {slot[s].w, slot[s].h, (float)ax / AW, 1.0f - (float)ay / AH, (float)(ax + slot[s].w) / AW,
                             1.0f - (float)(ay + slot[s].h) / AH};
    C2D_Image img = {&atlas, &sub};
    C2D_ImageTint tint;
    C2D_PlainImageTint(&tint, col, 1.0f);
    /* same baseline as the shared font run drawn at y */
    float top = y + sys_base - xf->tg->baselinePos * sy;
    C2D_DrawImageAt(img, x + cw->left * sx, top, 0.5f, &tint, sx * slot[s].kx, sy * slot[s].ky);
    return adv;
}

void xf_exit(void) {
    for (int f = 0; f < XF_N; f++) {
        XFont *x = &X[f];
        if (x->fp) fclose(x->fp);
        xfree(x->hdr);
        xfree(x->tab);
        free(x->rd);
        memset(x, 0, sizeof *x);
    }
    if (atlas_ok) C3D_TexDelete(&atlas);
    atlas_ok = false;
}

#ifdef UKBD_DEBUGLOG
void xf_debug_draw_atlas(void) {
    if (!atlas_ok) return;
    Tex3DS_SubTexture sub = {AW, AH, 0.0f, 1.0f, 1.0f, 0.0f};
    C2D_Image img = {&atlas, &sub};
    C2D_ImageTint tint;
    C2D_PlainImageTint(&tint, C2D_Color32(255, 0, 0, 255), 1.0f);
    C2D_DrawRectSolid(0, 0, 0.5f, 128, 128, C2D_Color32(255, 255, 255, 255));
    C2D_DrawImageAt(img, 0, 0, 0.5f, &tint, 0.25f, 0.25f);
}
#endif
