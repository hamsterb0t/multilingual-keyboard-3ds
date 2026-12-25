/* Extra system fonts without loading them whole.
 * A library applet has ~1.6 MB of free linear memory, but the console's other shared fonts are 2.9-3.4 MB once
 * decompressed (cbf_std / zh-Hans-CN / zh-Hant-TW), so C2D_FontLoadSystem() fails and hanzi show as '?'.
 * Instead each font is decompressed once (streaming LZ11) from its NAND system-data title into an SD cache
 * file on the user's own card, only the width/map tables (~50 KB) stay in memory, and the glyphs actually drawn
 * are copied one by one into a small A4 atlas texture. */
#pragma once
#include <3ds.h>
#include <citro2d.h>

enum { XF_STD, XF_CN, XF_KR, XF_TW, XF_N };

void xf_init(u8 region);              /* region = CFG_REGION_*; its own font stays the shared system font */
void xf_exit(void);
int xf_system(void);                  /* XF_* index of the font that is in the shared block now, -1 = a mixed one */
int xf_own(void);                     /* XF_* index of the font the console of this region starts with */
int xf_shared_is(const char *tag, int own);
/* glyph index of c in font f (XF_*), or -1; opens/builds the font on first use */
int xf_glyph(int f, u16 c);
/* state of font f: 0 = not tried, 1 = open, -1 = failed */
int xf_state(int f);
/* draw (or only measure) one glyph; returns advance. y = top of the line as for C2D_DrawText,
 * sys_base = baseline of the shared font in the same scale (keeps mixed runs on one baseline) */
float xf_draw(int f, int glyph, float x, float y, float sx, float sy, float sys_base, u32 col, bool measure);
FINF_s *xf_info(int f);
void xf_frame(void);                  /* call once per frame (atlas replacement clock) */
extern void (*xf_log)(const char *fmt, ...);   /* optional debug sink */
/* build the SD cache of font f now (settings app / first use); returns true when the cache exists */
bool xf_build(int f);
void xf_forget(int f);                /* throws its SD cache away: the console has another font now */
bool xf_cached(int f);                /* a complete SD cache of font f exists */
bool xf_usable(int f);                /* the cache or FontSwap's file of font f opens: its letters can be drawn */
