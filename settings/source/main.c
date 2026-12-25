/* Multilingual Keyboard 설정 — chooses the keyboard languages / input methods, their order and
 * the default one, saved to sdmc:/3ds/ukbd/config.ini (read by the replacement keyboard applet).
 * The keyboard can be tried right here (SELECT / [키보드 시험]). */
#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "../../applet/source/xfont.h"
#include "cfgkeep.h"
#include "fontget.h"
#include "savefile.h"
#include "uitext.h"

typedef struct { const char *id, *name; } Method;   /* what each one is: UI_TEXT[][S_METHOD + index] */
static const Method METHODS[] = {
    {"ko", "한국어 두벌식"}, {"ko_cji", "한국어 천지인"}, {"ja", "日本語 ローマ字"}, {"ja_kata", "日本語 カタカナ"},
    {"ja_50", "日本語 50音表"}, {"ja_cell", "日本語 ケータイ"}, {"zh_py", "中文 拼音"}, {"zh_zy", "中文 注音"},
    {"zh_cj", "中文 倉頡"}, {"ru", "Русский"}, {"eu", "Europe (àéß)"},
};
#define NM (int)(sizeof METHODS / sizeof *METHODS)
_Static_assert(sizeof METHODS / sizeof *METHODS == S_N - S_METHOD, "a line of UI_TEXT for every method");

/* this app's own language: the console's, or the one picked here (kept apart from config.ini, which waits for [저장]) */
static int ui_sys = UL_EN, ui_pick = -1;   /* -1 = follow the console */
static int ui_now(void) { return ui_pick >= 0 ? ui_pick : ui_sys; }
static const char *tr(int id) { return UI_TEXT[ui_now()][id]; }
#define UI_CFG "sdmc:/3ds/ukbd/settings.ini"
static void ui_load(void) {
    char line[64], id[16];
    save_recover(UI_CFG);
    FILE *f = fopen(UI_CFG, "r");
    if (!f) return;
    while (fgets(line, sizeof line, f))
        if (sscanf(line, " ui_language=%15[a-z_]", id) == 1) ui_pick = ui_from_id(id);
    fclose(f);
}
static bool is_there(const char *path) { struct stat st; return !stat(path, &st); }
/* A save that failed may have been one bad moment of the SD card: put a file that was left between remove and rename back,
 * then try once more. Not when that fails: only the .tmp file has the user's lines then. */
static bool save_again(bool (*save_fn)(void), const char *path) {
    char tmp[64];
    if (save_fn()) return true;
    svcSleepThread(300000000LL);
    save_recover(path);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    if (!is_there(path) && is_there(tmp)) return false;
    return save_fn();
}
static bool ui_save(void) {
    char out[64];
    int n = snprintf(out, sizeof out, "ui_language=%s\n", ui_pick >= 0 ? UL_ID[ui_pick] : "auto");
    mkdir("sdmc:/3ds", 0777);
    mkdir("sdmc:/3ds/ukbd", 0777);
    return save_file(UI_CFG, out, (size_t)n);
}

static int order[NM], nord;   /* order of all methods (enabled first) */
static bool enabled[NM];
static int def_idx = -1;      /* -1 = English */
static C2D_TextBuf tb;
#define RX_UP 214
#define RX_DN 238
#define RX_DEF 268

static int find_id(const char *id) {
    for (int i = 0; i < NM; i++) if (!strcmp(METHODS[i].id, id)) return i;
    return -1;
}

static void load(void) {
    nord = 0;
    char langs[256] = "ko,ja,zh_py,zh_zy,zh_cj,ru,eu", def[32] = "";
    save_recover("sdmc:/3ds/ukbd/config.ini");
    FILE *f = fopen("sdmc:/3ds/ukbd/config.ini", "r");
    if (f) {
        char line[256];
        while (fgets(line, sizeof line, f)) {
            char *nl = strpbrk(line, "\r\n");
            if (nl) *nl = 0;
            char *ln = line;   /* Notepad "UTF-8 (BOM)" files start with EF BB BF; also allow leading/trailing blanks */
            if ((unsigned char)ln[0] == 0xEF && (unsigned char)ln[1] == 0xBB && (unsigned char)ln[2] == 0xBF) ln += 3;
            while (*ln == ' ' || *ln == '	') ln++;
            for (char *e = ln + strlen(ln); e > ln && (e[-1] == ' ' || e[-1] == '	'); ) *--e = 0;
            if (!strncmp(ln, "languages=", 10)) snprintf(langs, sizeof langs, "%s", ln + 10);
            else if (!strncmp(ln, "default=", 8)) { char *v = ln + 8; while (*v == ' ') v++; snprintf(def, sizeof def, "%s", v); }
        }
        fclose(f);
    }
    char *save, *tok = strtok_r(langs, ", ", &save);
    while (tok) {
        int i = find_id(tok);
        if (i >= 0 && !enabled[i]) { enabled[i] = true; order[nord++] = i; }
        tok = strtok_r(NULL, ", ", &save);
    }
    for (int i = 0; i < NM; i++) if (!enabled[i]) order[nord++] = i;
    def_idx = def[0] ? find_id(def) : -1;
}

#define CFG "sdmc:/3ds/ukbd/config.ini"
static bool save(void) {
    static char out[512 + 16384];   /* our lines (12 ids: < 200 bytes), then the kept ones */
    size_t n = (size_t)snprintf(out, 512, CFG_HEAD "\nlanguages=");
    bool first = true;
    for (int k = 0; k < nord; k++)
        if (enabled[order[k]]) { n += (size_t)snprintf(out + n, 512 - n, "%s%s", first ? "" : ",", METHODS[order[k]].id); first = false; }
    n += (size_t)snprintf(out + n, 512 - n, "\ndefault=%s\n", def_idx >= 0 ? METHODS[def_idx].id : "en");
    FILE *f = fopen(CFG, "r");
    if (f) {
        n += cfg_keep(f, out + n, sizeof out - n);
        bool whole = feof(f);
        fclose(f);
        if (!whole) return false;   /* read error or more than fits: do not drop the user's lines */
    }
    mkdir("sdmc:/3ds", 0777);
    mkdir("sdmc:/3ds/ukbd", 0777);
    return save_file(CFG, out, n);
}

/* The keyboard applet cannot hold another whole system font, so it reads glyphs from SD caches of the console's
 * own fonts (applet/source/xfont.c). Build the ones the enabled methods need now, instead of on the first use. */
typedef enum { NOTE_NONE, NOTE_SAVING, NOTE_SAVED, NOTE_SAVED_NOFONT, NOTE_FAILED, NOTE_ASK, NOTE_GETTING, NOTE_NOWIFI, NOTE_NONAND, NOTE_NOGET,
               NOTE_ASKFIX, NOTE_LOST, NOTE_FIXED, NOTE_NOPOWER, NOTE_NOFIX } Note;
static u32 lacking;     /* 1 << XF_*: fonts to ask about, not in this console and no copy on the SD */
static bool declined;   /* asked once: not again until the app is started anew */
static bool replaced, keep;   /* the console has another Korean font, which cannot be used; the user keeps it */
/* the font can be drawn afterwards: a cache that opens, a cache made now (tried twice), or FontSwap's file */
static bool font_ready(int f, int *built) {
    if (xf_cached(f) && xf_usable(f)) return true;
    for (int i = 0; i < 2; i++) if (xf_build(f) && xf_usable(f)) { ++*built; return true; }
    return xf_usable(f);
}
static Note save_all(char *msg, size_t n) {
    if (!save_again(save, CFG)) { snprintf(msg, n, "! config.ini"); return NOTE_FAILED; }
    bool need[XF_N] = {0};
    for (int i = 0; i < NM; i++) {
        if (!enabled[i]) continue;
        const char *id = METHODS[i].id;
        if (!strncmp(id, "ko", 2)) need[XF_KR] = true;
        else if (!strcmp(id, "zh_py")) need[XF_CN] = true;
        else if (!strncmp(id, "zh", 2)) need[XF_TW] = true;
        else need[XF_STD] = true;   /* ja, ru, eu: kana/kanji, Cyrillic, accented Latin */
    }
    need[xf_own()] = false;
    int built = 0, failed = 0;
    lacking = 0;
    replaced = false;
    for (int f = 0; f < XF_N; f++)
        if (need[f] && !font_ready(f, &built)) {
            failed++;
            if (fontget_missing(f)) lacking |= 1u << f;
            else if (f == XF_KR && !keep) replaced = fontget_kr_replaced();
        }
    if (failed) snprintf(msg, n, "! sdmc:/3ds/ukbd/cache (%d)", failed);
    else if (built) snprintf(msg, n, "sdmc:/3ds/ukbd/config.ini, cache (+%d)", built);
    else snprintf(msg, n, "sdmc:/3ds/ukbd/config.ini");
    return !failed ? NOTE_SAVED : lacking && !declined ? NOTE_ASK : replaced ? NOTE_ASKFIX : NOTE_SAVED_NOFONT;
}

/* per character: the console's fonts in turn (a regular app can hold them all; NULL = shared font) */
static C2D_Font sf[XF_N];
static bool sf_ok[XF_N];
static s8 font_of[0x10000];   /* 0 = not looked up yet, else the font + 1 (looking up every letter each frame is slow) */
static int find_font(unsigned c) {
    int ui = ui_now(), own = ui == UL_KO ? XF_KR : ui == UL_ZH ? XF_CN : ui == UL_TW ? XF_TW : XF_STD;
    bool hangul = (c >= 0xAC00 && c <= 0xD7A3) || (c >= 0x3131 && c <= 0x318E);
    int ord[1 + XF_N] = {hangul ? XF_KR : own, XF_STD, XF_CN, XF_TW, XF_KR};
    for (int k = 0; k <= XF_N; k++) {
        int f = ord[k];
        if (sf_ok[f] && C2D_FontGlyphIndexFromCodePoint(sf[f], c) != C2D_FontGetInfo(sf[f])->alterCharIndex) return f;
    }
    return xf_own();
}
static int pick_font(unsigned c) {
    if (c > 0xFFFF) return xf_own();
    if (!font_of[c]) font_of[c] = (s8)(find_font(c) + 1);
    return font_of[c] - 1;
}
static const char *utf8_next(const char *p, unsigned *c) {
    const unsigned char *u = (const unsigned char *)p;
    if (u[0] < 0x80) { *c = u[0]; return p + 1; }
    if ((u[0] & 0xE0) == 0xC0 && u[1]) { *c = (u[0] & 0x1F) << 6 | (u[1] & 0x3F); return p + 2; }
    if ((u[0] & 0xF0) == 0xE0 && u[1] && u[2]) { *c = (u[0] & 0x0F) << 12 | (u[1] & 0x3F) << 6 | (u[2] & 0x3F); return p + 3; }
    *c = '?';
    return p + 1;
}
/* draws (or only measures) one line; returns its right end */
static float text_run(float x, float y, float s, u32 col, const char *str, bool draw) {
    while (*str) {
        unsigned c;
        const char *q = utf8_next(str, &c), *e = q;
        int f = pick_font(c);
        while (*e) {
            const char *n = utf8_next(e, &c);
            if (c != ' ' && pick_font(c) != f) break;
            e = n;
        }
        char run[256];
        size_t n = (size_t)(e - str) < sizeof run - 1 ? (size_t)(e - str) : sizeof run - 1;
        memcpy(run, str, n);
        run[n] = 0;
        C2D_Text t;
        C2D_TextFontParse(&t, sf[f], tb, run);
        C2D_TextOptimize(&t);
        if (draw) C2D_DrawText(&t, C2D_WithColor, x, y, 0.5f, s, s, col);
        float w;
        C2D_TextGetDimensions(&t, s, s, &w, NULL);
        x += w;
        str = e;
    }
    return x;
}
static void text(float x, float y, float s, u32 col, const char *str) { text_run(x, y, s, col, str, true); }
/* at most max wide: smaller letters, on the same middle line, when a language needs more room */
static float fit(float s, float max, const char *str, float *y) {
    float w = text_run(0, 0, s, 0, str, false), k = w > max ? max / w : 1;
    *y += 15 * s * (1 - k);
    return s * k;
}
static void text_fit(float x, float y, float s, float max, u32 col, const char *str) { s = fit(s, max, str, &y); text(x, y, s, col, str); }
static void text_mid(float x, float y, float s, float max, u32 col, const char *str) {
    s = fit(s, max, str, &y);
    text(x - text_run(0, 0, s, col, str, false) / 2, y, s, col, str);
}

/* what [저장] did, in the middle of the bottom screen */
#define NOTE_MS 2000   /* twice that for bad news. Any key or touch takes it away */
#define ASK_X1 16      /* the two buttons of the question */
#define ASK_X2 164
#define ASK_Y 140
#define ASK_W 140
#define ASK_H 40
#define FIX_X 20       /* the buttons of the other question, one below the other */
#define FIX_Y1 124
#define FIX_Y2 162
#define FIX_W 280
#define FIX_H 32
static void draw_note(Note note) {
    static const struct { UiStr head, more; } N[] = {
        [NOTE_SAVING] = {S_SAVING, S_WAIT}, [NOTE_SAVED] = {S_SAVED, S_NEXT},
        [NOTE_SAVED_NOFONT] = {S_SAVED, S_NOFONT}, [NOTE_FAILED] = {S_FAILED, S_SDCARD},
        [NOTE_ASK] = {S_ASK, S_ASKGET}, [NOTE_GETTING] = {S_GETTING, S_POWER},
        [NOTE_NOWIFI] = {S_GETFAIL, S_WIFI}, [NOTE_NONAND] = {S_GETFAIL, S_NANDFULL}, [NOTE_NOGET] = {S_GETFAIL, S_NOFONT},
        [NOTE_FIXED] = {S_RDONE, S_NEXT}, [NOTE_NOPOWER] = {S_RFAIL, S_ELOW}, [NOTE_NOFIX] = {S_RFAIL, S_NOFONT},
    };
    if (note == NOTE_NONE) return;
    const u32 edge = note == NOTE_FAILED || (note >= NOTE_NOWIFI && note != NOTE_ASKFIX && note != NOTE_FIXED) ? C2D_Color32(210, 60, 50, 255) : note == NOTE_SAVING || note == NOTE_GETTING ? C2D_Color32(140, 140, 140, 255) : C2D_Color32(70, 190, 170, 255);
    C2D_DrawRectSolid(0, 0, 0.5f, 320, 240, C2D_Color32(0, 0, 0, 90));
    if (note == NOTE_ASK) {
        const u32 ink = C2D_Color32(40, 40, 40, 255), white = C2D_Color32(255, 255, 255, 255);
        char b[200], mb[16];
        u32 size = 0;
        for (int f = 0; f < XF_N; f++) if (lacking >> f & 1) size += fontget_size(f);
        size = (size * 10 + 0xFFFFF) >> 20;   /* tenths of a MB, rounded up */
        snprintf(mb, sizeof mb, "%lu.%lu", size / 10, size % 10);
        snprintf(b, sizeof b, tr(S_ASKGET), mb);
        C2D_DrawRectSolid(6, 48, 0.5f, 308, 144, edge);
        C2D_DrawRectSolid(9, 51, 0.5f, 302, 138, white);
        text_mid(160, 60, 0.65f, 290, edge, tr(S_ASK));
        text_mid(160, 84, 0.5f, 290, ink, b);
        text_mid(160, 102, 0.5f, 290, ink, tr(S_ASKINFO));
        text_mid(160, 118, 0.5f, 290, ink, tr(S_ASKKEEP));
        C2D_DrawRectSolid(ASK_X1, ASK_Y, 0.5f, ASK_W, ASK_H, C2D_Color32(225, 225, 218, 255));
        C2D_DrawRectSolid(ASK_X2, ASK_Y, 0.5f, ASK_W, ASK_H, edge);
        snprintf(b, sizeof b, "B  %s", tr(S_LATER));
        text_mid(ASK_X1 + ASK_W / 2, ASK_Y + 10, 0.55f, ASK_W - 8, ink, b);
        snprintf(b, sizeof b, "A  %s", tr(S_GET));
        text_mid(ASK_X2 + ASK_W / 2, ASK_Y + 10, 0.55f, ASK_W - 8, white, b);
        return;
    }
    if (note == NOTE_ASKFIX || note == NOTE_LOST) {
        const u32 ink = C2D_Color32(40, 40, 40, 255), white = C2D_Color32(255, 255, 255, 255);
        char b[200];
        C2D_DrawRectSolid(6, 36, 0.5f, 308, 168, edge);
        C2D_DrawRectSolid(9, 39, 0.5f, 302, 162, white);
        text_mid(160, 48, 0.6f, 290, edge, tr(note == NOTE_LOST ? S_LOST1 : S_RQ1));
        if (note == NOTE_LOST) text_mid(160, 78, 0.5f, 290, ink, tr(S_LOST2));
        else {
            text_mid(160, 72, 0.45f, 290, ink, tr(S_NOFONT));
            text_mid(160, 88, 0.45f, 290, ink, tr(S_RQ2));
            text_mid(160, 104, 0.45f, 290, C2D_Color32(210, 60, 50, 255), tr(S_RQ4));
        }
        C2D_DrawRectSolid(FIX_X, FIX_Y1, 0.5f, FIX_W, FIX_H, edge);
        snprintf(b, sizeof b, "X  %s", tr(S_RGET));
        text_mid(160, FIX_Y1 + 7, 0.55f, FIX_W - 8, white, b);
        if (note == NOTE_LOST) return;   /* nothing else until the console has its font again */
        C2D_DrawRectSolid(FIX_X, FIX_Y2, 0.5f, FIX_W, FIX_H, C2D_Color32(225, 225, 218, 255));
        snprintf(b, sizeof b, "B  %s", tr(S_LATER));
        text_mid(160, FIX_Y2 + 7, 0.55f, FIX_W - 8, ink, b);
        return;
    }
    C2D_DrawRectSolid(26, 68, 0.5f, 268, 84, edge);
    C2D_DrawRectSolid(29, 71, 0.5f, 262, 78, C2D_Color32(255, 255, 255, 255));
    text_mid(160, 84, 0.8f, 246, edge, tr(N[note].head));
    text_mid(160, 118, 0.5f, 246, C2D_Color32(40, 40, 40, 255), tr(N[note].more));
}

/* the download: only the bottom screen, with a bar. HOME and sleep are off meanwhile */
static C3D_RenderTarget *s_bot;
static void get_step(int percent) {
    aptMainLoop();   /* answers the system */
    C2D_TextBufClear(tb);
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C2D_TargetClear(s_bot, C2D_Color32(245, 245, 240, 255));
    C2D_SceneBegin(s_bot);
    draw_note(NOTE_GETTING);
    C2D_DrawRectSolid(26, 160, 0.5f, 268, 12, C2D_Color32(225, 225, 218, 255));
    C2D_DrawRectSolid(26, 160, 0.5f, 268.0f * (percent > 100 ? 100 : percent) / 100, 12, C2D_Color32(70, 190, 170, 255));
    C3D_FrameEnd(0);
}
static const CFG_Region FR[XF_N] = {CFG_REGION_JPN, CFG_REGION_CHN, CFG_REGION_KOR, CFG_REGION_TWN};
static Note get_fonts(char *msg, size_t n) {
    Result code = 0;
    int built = 0, failed = 0;
    aptSetHomeAllowed(false);
    aptSetSleepAllowed(false);
    get_step(0);
    FgResult r = fontget_install(lacking, get_step, &code);
    if (r == FG_OK) {
        cfguInit();   /* C2D_FontLoadSystem asks it for the console region */
        for (int f = 0; f < XF_N; f++) {
            if (!(lacking >> f & 1)) continue;
            if (!font_ready(f, &built)) failed++;
            if (!sf[f] && f != xf_own() && (sf[f] = C2D_FontLoadSystem(FR[f]))) sf_ok[f] = true;   /* for this app's own words */
        }
        cfguExit();
        memset(font_of, 0, sizeof font_of);
        lacking = 0;
    }
    aptSetSleepAllowed(true);
    aptSetHomeAllowed(true);
    if (r != FG_OK) {
        snprintf(msg, n, "! %08lX (%d)", (u32)code, r);
        return r == FG_NET ? NOTE_NOWIFI : r == FG_SPACE ? NOTE_NONAND : NOTE_NOGET;
    }
    if (failed) { snprintf(msg, n, "! sdmc:/3ds/ukbd/cache (%d)", failed); return NOTE_SAVED_NOFONT; }
    snprintf(msg, n, "sdmc:/3ds/ukbd/config.ini, cache (+%d)", built);
    return NOTE_SAVED;
}
/* the original Korean font in place of one that cannot be used. HOME and sleep stay off while the console has no Korean font */
static Note fix_font(char *msg, size_t n) {
    Result code = 0;
    int built = 0;
    aptSetHomeAllowed(false);
    aptSetSleepAllowed(false);
    get_step(0);
    FgResult r = fontget_restore_kr(get_step, &code);
    if (r == FG_LOST) { snprintf(msg, n, "! %08lX", (u32)code); return NOTE_LOST; }
    bool ok = r == FG_OK, cached = true;
    if (ok) {
        replaced = false;
        xf_forget(XF_KR);
        cached = font_ready(XF_KR, &built);
        if (sf[XF_KR]) C2D_FontFree(sf[XF_KR]);
        cfguInit();
        sf[XF_KR] = C2D_FontLoadSystem(FR[XF_KR]);
        cfguExit();
        sf_ok[XF_KR] = sf[XF_KR] != NULL;
        memset(font_of, 0, sizeof font_of);
    }
    aptSetSleepAllowed(true);
    aptSetHomeAllowed(true);
    if (ok) {
        if (cached) snprintf(msg, n, "sdmc:/3ds/ukbd/config.ini, cache (+%d)", built);
        else snprintf(msg, n, "! sdmc:/3ds/ukbd/cache");
        return NOTE_FIXED;
    }
    snprintf(msg, n, "! %08lX (%d)", (u32)code, r);
    return r == FG_NET ? NOTE_NOWIFI : r == FG_SPACE ? NOTE_NONAND : r == FG_POWER ? NOTE_NOPOWER : NOTE_NOFIX;
}

/* the list of this app's languages over the bottom screen: 0 = follow the console, then two columns of six */
static const u8 UL_SHOW[UL_N] = {UL_KO, UL_EN, UL_JA, UL_ZH, UL_TW, UL_FR, UL_DE, UL_IT, UL_ES, UL_PT, UL_NL, UL_RU};
static void lang_box(int i, float *x, float *y, float *w) {
    *x = i ? 8 + 154 * ((i - 1) / 6) : 8;
    *y = i ? 68 + 28 * ((i - 1) % 6) : 34;
    *w = i ? 150 : 304;
}
static int lang_hit(int px, int py) {
    for (int i = 0; i <= UL_N; i++) {
        float x, y, w;
        lang_box(i, &x, &y, &w);
        if (px >= x && px < x + w && py >= y && py < y + 26) return i;
    }
    return -1;
}
static int lang_row(void) {   /* the row of the language in use */
    for (int i = 0; i < UL_N; i++) if (ui_pick == UL_SHOW[i]) return i + 1;
    return 0;
}
static void draw_langs(int sel) {
    const u32 TEAL = C2D_Color32(70, 190, 170, 255), INK = C2D_Color32(40, 40, 40, 255), WHITE = C2D_Color32(255, 255, 255, 255);
    C2D_DrawRectSolid(0, 0, 0.5f, 320, 240, C2D_Color32(245, 245, 240, 255));
    C2D_DrawRectSolid(0, 0, 0.5f, 320, 28, TEAL);
    text_mid(160, 5, 0.6f, 300, WHITE, ui_now() == UL_EN ? "Language" : tr(S_LANG));
    for (int i = 0; i <= UL_N; i++) {
        float x, y, w;
        char a[96];
        lang_box(i, &x, &y, &w);
        bool on = i == lang_row();
        if (i) snprintf(a, sizeof a, "%s", UL_NAME[UL_SHOW[i - 1]]);
        else snprintf(a, sizeof a, tr(S_AUTO), UL_NAME[ui_sys]);
        if (i == sel) C2D_DrawRectSolid(x - 2, y - 2, 0.5f, w + 4, 30, C2D_Color32(230, 110, 40, 255));
        C2D_DrawRectSolid(x, y, 0.5f, w, 26, on ? TEAL : C2D_Color32(225, 225, 218, 255));
        text_mid(x + w / 2, y + 5, 0.55f, w - 8, on ? WHITE : INK, a);
    }
}

static char result[256];
static bool tried, result_ok;
static void try_keyboard(void) {
    SwkbdState kb;
    char buf[256] = "";
    swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, -1);
    swkbdSetHintText(&kb, tr(S_HINT));
    SwkbdButton b = swkbdInputText(&kb, buf, sizeof buf);
    result_ok = b == SWKBD_BUTTON_CONFIRM;
    snprintf(result, sizeof result, "%s", buf);
    tried = true;
    /* the press that closed the keyboard must not open it again (SELECT, or [취소] over [키보드 시험]) */
    do { gspWaitForVBlank(); hidScanInput(); } while (aptMainLoop() && hidKeysHeld());
}

int main(void) {
    gfxInitDefault();
    cfguInit();
    u8 region = 0;
    CFGU_SecureInfoGetRegion(&region);
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    C3D_RenderTarget *top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget *bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    tb = C2D_TextBufNew(4096);
    xf_init(region);
    s_bot = bot;
    for (int f = 0; f < XF_N; f++) {
        sf[f] = f == xf_own() ? NULL : C2D_FontLoadSystem(FR[f]);
        sf_ok[f] = f == xf_own() || sf[f];
    }
    u8 sl = CFG_LANGUAGE_EN;
    if (R_SUCCEEDED(CFGU_GetSystemLanguage(&sl))) ui_sys = ui_from_system(sl);
    cfguExit();   /* only now: C2D_FontLoadSystem asks CFG for the console region and falls back to the shared font */
    load();
    ui_load();

    int sel = 0, lang_sel = -1;   /* lang_sel >= 0: the language list is open */
    char status[160] = "";
    Note note = NOTE_NONE;
    u64 note_end = 0;
    bool try_after = false;
    const u32 BG = C2D_Color32(245, 245, 240, 255), INK = C2D_Color32(40, 40, 40, 255), GRAY = C2D_Color32(140, 140, 140, 255);
    const u32 LIGHT = C2D_Color32(225, 225, 218, 255);
    const u32 TEAL = C2D_Color32(70, 190, 170, 255), SEL = C2D_Color32(255, 200, 150, 255), ORANGE = C2D_Color32(230, 110, 40, 255);
    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        bool get = false, answered = false, fix = false;
        if (note == NOTE_ASK) {   /* stays until it is answered */
            touchPosition tp = {0};
            if (down & KEY_TOUCH) hidTouchRead(&tp);
            bool on = (down & KEY_TOUCH) && tp.py >= ASK_Y && tp.py < ASK_Y + ASK_H;
            get = down & KEY_A || (on && tp.px >= ASK_X2 && tp.px < ASK_X2 + ASK_W);
            answered = get || down & KEY_B || (on && tp.px >= ASK_X1 && tp.px < ASK_X1 + ASK_W);
            down = 0;
        } else if (note == NOTE_ASKFIX || note == NOTE_LOST) {
            touchPosition tp = {0};
            if (down & KEY_TOUCH) hidTouchRead(&tp);
            bool on = (down & KEY_TOUCH) && tp.px >= FIX_X && tp.px < FIX_X + FIX_W;
            fix = down & KEY_X || (on && tp.py >= FIX_Y1 && tp.py < FIX_Y1 + FIX_H);
            if (note == NOTE_ASKFIX && !fix && (down & KEY_B || (on && tp.py >= FIX_Y2 && tp.py < FIX_Y2 + FIX_H))) answered = keep = true;
            down = 0;
        } else if (note && (down || osGetTime() >= note_end)) note = NOTE_NONE;
        if (lang_sel >= 0) {
            int pick = -1;
            if (down & KEY_DUP) lang_sel = (lang_sel + UL_N) % (UL_N + 1);
            if (down & KEY_DDOWN) lang_sel = (lang_sel + 1) % (UL_N + 1);
            if ((down & (KEY_DLEFT | KEY_DRIGHT)) && lang_sel) lang_sel = lang_sel > 6 ? lang_sel - 6 : lang_sel + 6;
            if (down & KEY_A) pick = lang_sel;
            if (down & KEY_TOUCH) { touchPosition tp; hidTouchRead(&tp); pick = lang_hit(tp.px, tp.py); }
            if (down & (KEY_B | KEY_L)) lang_sel = -1;
            if (pick >= 0) {
                ui_pick = pick ? UL_SHOW[pick - 1] : -1;
                memset(font_of, 0, sizeof font_of);
                lang_sel = -1;
                if (!save_again(ui_save, UI_CFG)) { note = NOTE_FAILED; note_end = osGetTime() + 2 * NOTE_MS; }
            }
            down = 0;
        } else if (down & KEY_L) { lang_sel = lang_row(); down = 0; }
        if (down & KEY_DUP) sel = (sel + nord - 1) % nord;
        if (down & KEY_DDOWN) sel = (sel + 1) % nord;
        if (down & KEY_A) enabled[order[sel]] = !enabled[order[sel]];
        if ((down & KEY_X) && sel > 0) { int t = order[sel]; order[sel] = order[sel - 1]; order[sel - 1] = t; sel--; }
        if ((down & KEY_Y) && sel < nord - 1) { int t = order[sel]; order[sel] = order[sel + 1]; order[sel + 1] = t; sel++; }
        if (down & KEY_R) def_idx = def_idx == order[sel] ? -1 : order[sel];
        if (down & (KEY_START | KEY_SELECT)) { note = NOTE_SAVING; try_after = down & KEY_SELECT; }
        if (down & KEY_B) break;
        if (down & KEY_TOUCH) {
            touchPosition tp;
            hidTouchRead(&tp);
            if (tp.py >= 200 && tp.px < 80) lang_sel = lang_row();
            else if (tp.py >= 200) { note = NOTE_SAVING; try_after = tp.px < 200; }
            else if (tp.py >= 8 && tp.py < 8 + 17 * nord) {
                int k = (tp.py - 8) / 17;
                if (tp.px >= RX_UP && tp.px < RX_UP + 22) { if (k > 0) { int t = order[k]; order[k] = order[k - 1]; order[k - 1] = t; } sel = k > 0 ? k - 1 : 0; }
                else if (tp.px >= RX_DN && tp.px < RX_DN + 22) { if (k < nord - 1) { int t = order[k]; order[k] = order[k + 1]; order[k + 1] = t; } sel = k < nord - 1 ? k + 1 : k; }
                else if (tp.px >= RX_DEF) { def_idx = def_idx == order[k] ? -1 : order[k]; sel = k; }
                else { if (k == sel) enabled[order[k]] = !enabled[order[k]]; sel = k; }
            }
        }

        C2D_TextBufClear(tb);
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TargetClear(top, BG);
        C2D_SceneBegin(top);
        C2D_DrawRectSolid(0, 0, 0.5f, 400, 28, TEAL);
        text_fit(10, 5, 0.7f, 380, C2D_Color32(255, 255, 255, 255), tr(S_TITLE));
        text_fit(10, 40, 0.5f, 380, INK, tr(S_TOUCH));
        text_fit(10, 60, 0.5f, 380, INK, tr(S_KEYS));
        text_fit(10, 90, 0.5f, 380, GRAY, tr(S_INFO1));
        text_fit(10, 108, 0.5f, 380, GRAY, tr(S_INFO2));
        char d[400];
        snprintf(d, sizeof d, tr(S_FIRST), def_idx >= 0 ? METHODS[def_idx].name : "English (ABC)");
        text_fit(10, 140, 0.55f, 380, ORANGE, d);
        text_fit(10, 165, 0.5f, 380, INK, tr(S_METHOD + order[sel]));
        if (tried) {
            snprintf(d, sizeof d, tr(result_ok ? S_RES_OK : S_RES_NO), result);
            text(10, 190, 0.45f, GRAY, d);
        }
        text(10, 212, 0.45f, GRAY, status);

        C2D_TargetClear(bot, BG);
        C2D_SceneBegin(bot);
        for (int k = 0; k < nord; k++) {
            float y = 8 + 17 * k;
            const Method *m = &METHODS[order[k]];
            if (k == sel) C2D_DrawRectSolid(4, y - 1, 0.5f, 312, 17, SEL);
            C2D_DrawRectSolid(10, y + 2, 0.5f, 12, 12, enabled[order[k]] ? TEAL : GRAY);
            text(30, y, 0.5f, enabled[order[k]] ? INK : GRAY, m->name);
            C2D_DrawRectSolid(RX_UP, y, 0.5f, 20, 15, k == sel ? TEAL : LIGHT);
            C2D_DrawRectSolid(RX_DN, y, 0.5f, 20, 15, k == sel ? TEAL : LIGHT);
            C2D_DrawTriangle(RX_UP + 10, y + 3, INK, RX_UP + 4, y + 12, INK, RX_UP + 16, y + 12, INK, 0.5f);
            C2D_DrawTriangle(RX_DN + 10, y + 12, INK, RX_DN + 4, y + 3, INK, RX_DN + 16, y + 3, INK, 0.5f);
            C2D_DrawRectSolid(RX_DEF, y, 0.5f, 44, 15, order[k] == def_idx ? ORANGE : LIGHT);
            text_mid(RX_DEF + 22, y, 0.45f, 40, order[k] == def_idx ? C2D_Color32(255, 255, 255, 255) : GRAY, tr(S_DEF));
        }
        const u32 WHITE = C2D_Color32(255, 255, 255, 255);
        C2D_DrawRectSolid(0, 200, 0.5f, 79, 40, C2D_Color32(90, 120, 170, 255));
        C2D_DrawRectSolid(81, 200, 0.5f, 118, 40, TEAL);
        C2D_DrawRectSolid(201, 200, 0.5f, 119, 40, ORANGE);
        if (ui_now() == UL_EN) text_mid(40, 211, 0.55f, 72, WHITE, tr(S_LANG));
        else {   /* the English word too: to find the way back from a language one cannot read */
            text_mid(40, 204, 0.55f, 72, WHITE, tr(S_LANG));
            text_mid(40, 222, 0.4f, 72, WHITE, "Language");
        }
        text_mid(140, 210, 0.6f, 110, WHITE, tr(S_TRY));
        text_mid(260, 210, 0.6f, 110, WHITE, tr(S_SAVE));
        if (lang_sel >= 0) draw_langs(lang_sel);
        draw_note(note);
        C3D_FrameEnd(0);
        if (note == NOTE_SAVING) {   /* after its picture is up: making the font caches can take seconds */
            gspWaitForVBlank();
            gspWaitForVBlank();
            note = save_all(status, sizeof status);
        } else if (fix) note = fix_font(status, sizeof status);
        else if (answered && note == NOTE_ASKFIX) note = NOTE_SAVED_NOFONT;
        else if (answered) {
            if (get) note = get_fonts(status, sizeof status);
            else declined = true, note = NOTE_SAVED_NOFONT;
            if (replaced && !keep && (note == NOTE_SAVED || note == NOTE_SAVED_NOFONT)) note = NOTE_ASKFIX;   /* the other question */
        } else continue;
        if (note != NOTE_ASK && note != NOTE_ASKFIX && note != NOTE_LOST) {
            if (try_after) {   /* saved is what opening the keyboard shows anyway; bad news waits until it closes */
                try_keyboard();
                if (note == NOTE_SAVED || note == NOTE_FIXED) note = NOTE_NONE;
            }
            note_end = osGetTime() + (note == NOTE_SAVED ? NOTE_MS : 2 * NOTE_MS);
        }
    }
    for (int f = 0; f < XF_N; f++) if (sf[f]) C2D_FontFree(sf[f]);
    C2D_TextBufDelete(tb);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
