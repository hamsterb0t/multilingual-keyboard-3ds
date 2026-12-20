/* Minimal NintendoWare CTR layout runtime (independent implementation).
 * Reads the console's own stock keyboard RomFS at run time (LZ11 + DARC archives
 * holding BCLYT layouts, BCLIM textures, BCLAN animations, MSBT messages) and draws
 * it with citro3d, so the keyboard looks exactly like the stock one without shipping
 * any Nintendo data. */
#pragma once
#include <3ds.h>
#include <citro3d.h>
#include <citro2d.h>

/* ---- archives ---- */
typedef struct { u8 *buf; u32 size; } LArc;
bool larc_open(LArc *a, const char *path);           /* LZ11-compressed DARC (or plain) */
void larc_close(LArc *a);
const u8 *larc_get(const LArc *a, const char *name, u32 *size); /* match by file name */

/* ---- messages (MSBT) ---- */
typedef struct { u8 *buf; u32 size; } LMsg;
bool lmsg_open(LMsg *m, const char *path);
/* UTF-16 string for a label (control tags stripped), NULL if missing; *len = units */
const u16 *lmsg_get(const LMsg *m, const char *label, u32 *len);

/* ---- layouts ---- */
enum { LP_PANE, LP_PIC, LP_TXT, LP_WND, LP_BND };

typedef struct {
    char name[21];
    u8 black[4], white[4];
    s16 tex;            /* global texture id, -1 = none */
    u8 wrap_s, wrap_t;
    float tsrt[5];      /* translate x/y, rotate, scale x/y */
} LMat;

typedef struct {
    u8 type, vis, origin, alpha, flags;
    char name[17];
    s16 parent;
    float tx, ty, sx, sy, w, h;
    u8 vc[4][4];        /* TL TR BL BR */
    s16 mat;
    float uv[8];
    /* text */
    const u16 *text; u16 text_len; u8 tpos;
    float fw, fh;
    u8 fcol[2][4];
    /* window */
    u8 nframes; s16 fmat[4]; u8 fflip[4]; s16 cmat; u8 cvc[4][4]; float cuv[8];
} LPane;

typedef struct {
    u8 *file; u32 size;
    int npanes, nmats;
    LPane *panes, *base_panes;
    LMat *mats, *base_mats;
    /* text overrides (not reset by lyt_reset) */
    const u16 **otext; u16 *olen; s8 *ovis;
    /* computed */
    float *gx, *gy, *gsx, *gsy, *ga; u8 *gvis;
} Layout;

typedef struct { u8 *file; u32 size; s16 tex[64]; int ntex; } LAnim;

bool lyt_load(Layout *L, const LArc *a, const char *name);
void lyt_free(Layout *L);
int  lyt_find(const Layout *L, const char *pane);
void lyt_reset(Layout *L);                                  /* back to the file's state */
void lyt_set_text(Layout *L, const char *pane, const u16 *s, u16 len); /* s=NULL clears */
void lyt_set_vis(Layout *L, const char *pane, int vis);     /* -1 = file default */
bool lanim_load(LAnim *A, const LArc *a, const char *name);
void lanim_free(LAnim *A);
/* The regional stock keyboards have the same boards under other names and with small differences (see lyt.c): brings a loaded
 * layout or animation to the names and places of the Korean one, which main.c is written for. */
void lyt_unify(Layout *L, const char *file);
void lanim_unify(LAnim *A, const char *file);
/* first of the NULL-terminated stems whose <stem>.bclyt is in the archive, else the first one */
const char *larc_pick(const LArc *a, const char *const *stems);
/* apply animation state at `frame` (<0 = last frame) to the subtree of pane `root` (-1 = all) */
void lyt_anim(Layout *L, const LAnim *A, int root, float frame);
int lanim_list(const LAnim *A, char (*out)[21], int max);
void lyt_anim_as(Layout *L, const LAnim *A, int root, float frame, const char *rep, const char *own);
void lyt_update(Layout *L);                                 /* compute transforms */
/* screen rect of a pane (after lyt_update) */
void lyt_rect(const Layout *L, int i, float *x0, float *y0, float *x1, float *y1);
/* bounding pane (bnd1) under the point whose name starts with prefix, -1 if none */
int  lyt_hit(const Layout *L, const char *prefix, float x, float y);

/* text drawing callback: draws UTF-16 text at (x, y) top-left with scales and RGBA colour */
typedef float (*lyt_text_fn)(float x, float y, float sx, float sy, const u16 *s, size_t n, u32 abgr, bool measure);
void lyt_init_gfx(void);                                    /* shader, textures cache */
void lyt_draw(Layout *L, lyt_text_fn text);
void lyt_draw_quad(float x0, float y0, float x1, float y1, u32 abgr);  /* solid helper */
void lyt_begin(void);                                       /* bind our pipeline */
void lyt_end(void);                                         /* hand back to citro2d */
void lyt_set_offset(float dy);                              /* move what lyt_begin..lyt_end draws dy px down */
void lyt_tex_free_all(void);
